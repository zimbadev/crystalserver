////////////////////////////////////////////////////////////////////////
// Crystal Server - an opensource roleplaying game
////////////////////////////////////////////////////////////////////////
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <http://www.gnu.org/licenses/>.
////////////////////////////////////////////////////////////////////////

#include "server/network/protocol/protocol.hpp"

#include "config/configmanager.hpp"
#include "creatures/players/player.hpp"
#include "game/game.hpp"
#include "server/network/connection/connection.hpp"
#include "server/network/message/outputmessage.hpp"
#include "security/rsa.hpp"
#include "game/scheduling/dispatcher.hpp"
#include "utils/tools.hpp"

namespace {
	// A client that keeps sending packets encrypted with the wrong XTEA key (misconfigured bot)
	// gets every online character whose last login came from its IP killed.
	constexpr size_t XTEA_FAILURE_LIMIT = 5;
	constexpr int64_t XTEA_FAILURE_WINDOW_MS = 5 * 60 * 1000;

	// dispatcher thread only (posted via g_dispatcher().addEvent), so the static map needs no lock
	void onXteaDecryptFailure(uint32_t ip) {
		static std::map<uint32_t, std::vector<int64_t>> failures;

		const int64_t now = OTSYS_TIME();
		for (auto it = failures.begin(); it != failures.end();) {
			std::erase_if(it->second, [now](int64_t stamp) { return now - stamp > XTEA_FAILURE_WINDOW_MS; });
			if (it->second.empty()) {
				it = failures.erase(it);
			} else {
				++it;
			}
		}

		auto &stamps = failures[ip];
		stamps.emplace_back(now);
		if (stamps.size() < XTEA_FAILURE_LIMIT) {
			return;
		}
		failures.erase(ip);

		// Player::getIP() is already 0 here (Connection::close zeroes it), so match on the login IP
		std::vector<std::shared_ptr<Player>> targets;
		for (const auto &[playerId, player] : g_game().getPlayers()) {
			if (player && player->getLastIP() == ip && !player->isAccessPlayer() && !player->isRemoved() && player->getHealth() > 0) {
				targets.emplace_back(player);
			}
		}

		std::string names;
		for (const auto &player : targets) {
			if (!names.empty()) {
				names += ", ";
			}
			names += player->getName();
			player->changeHealth(-player->getHealth());
		}

		g_logger().warn(
			"[XTEA] {} decrypt failures within {} minutes from IP {} - killed {} character(s): {}",
			XTEA_FAILURE_LIMIT, XTEA_FAILURE_WINDOW_MS / 60000, convertIPToString(ip), targets.size(), names.empty() ? "none online" : names
		);
	}
}

Protocol::Protocol(const Connection_ptr &initConnection) :
	connectionPtr(initConnection) { }

void Protocol::onSendMessage(const OutputMessage_ptr &msg) {
	if (!rawMessages) {
		const uint32_t sendMessageChecksum = msg->getLength() >= 128 && compression(*msg) ? (1U << 31) : 0;

		if (!encryptionEnabled) {
			msg->writeMessageLength();
			return;
		}

		msg->writePaddingAmount();

		XTEA_encrypt(*msg);
		if (checksumMethod == CHECKSUM_METHOD_NONE) {
			msg->addCryptoHeader(false, 0);
		} else if (checksumMethod == CHECKSUM_METHOD_ADLER32) {
			msg->addCryptoHeader(true, adlerChecksum(msg->getOutputBuffer(), msg->getLength()));
		} else if (checksumMethod == CHECKSUM_METHOD_SEQUENCE) {
			msg->addCryptoHeader(true, sendMessageChecksum | (++serverSequenceNumber));
			if (serverSequenceNumber >= 0x7FFFFFFF) {
				serverSequenceNumber = 0;
			}
		}
	}
}

bool Protocol::sendRecvMessageCallback(NetworkMessage &msg) {
	if (encryptionEnabled && !XTEA_decrypt(msg)) {
		if (const auto &connection = getConnection()) {
			// read before close(), which zeroes the connection's ip
			const uint32_t ip = connection->getIP();
			g_logger().error(
				"[Protocol::onRecvMessage] - XTEA_decrypt Failed, IP: {}",
				convertIPToString(ip)
			);
			connection->close(FORCE_CLOSE);
			if (ip != 0) {
				g_dispatcher().addEvent([ip] { onXteaDecryptFailure(ip); }, __FUNCTION__);
			}
		} else {
			g_logger().error("[Protocol::onRecvMessage] - XTEA_decrypt Failed");
		}
		return true;
	}

	g_dispatcher().addEvent(
		[&msg, protocolWeak = std::weak_ptr<Protocol>(shared_from_this())]() {
			if (const auto &protocol = protocolWeak.lock()) {
				if (const auto &protocolConnection = protocol->getConnection()) {
					protocol->parsePacket(msg);
					protocolConnection->resumeWork();
				}
			}
		},
		__FUNCTION__
	);

	return true;
}

bool Protocol::onRecvMessage(NetworkMessage &msg) {
	if (checksumMethod != CHECKSUM_METHOD_NONE) {
		const auto recvChecksum = msg.get<uint32_t>();
		if (checksumMethod == CHECKSUM_METHOD_SEQUENCE) {
			if (recvChecksum == 0) {
				// checksum 0 indicate that the packet should be connection ping - 0x1C packet header
				// since we don't need that packet skip it
				return false;
			}

			const uint32_t checksum = ++clientSequenceNumber;
			if (clientSequenceNumber >= 0x7FFFFFFF) {
				clientSequenceNumber = 0;
			}

			if (recvChecksum != checksum) {
				// incorrect packet - skip it
				return false;
			}
		} else {
			uint32_t checksum;
			if (const int32_t len = msg.getLength() - msg.getBufferPosition();
			    len > 0) {
				checksum = adlerChecksum(msg.getBuffer() + msg.getBufferPosition(), len);
			} else {
				checksum = 0;
			}

			if (recvChecksum != checksum) {
				// incorrect packet - skip it
				return false;
			}
		}
	}

	return sendRecvMessageCallback(msg);
}

OutputMessage_ptr Protocol::getOutputBuffer(int32_t size) {
	// dispatcher thread
	if (!outputBuffer) {
		outputBuffer = OutputMessagePool::getOutputMessage();
	} else if ((outputBuffer->getLength() + size) > MAX_PROTOCOL_BODY_LENGTH) {
		send(outputBuffer);
		outputBuffer = OutputMessagePool::getOutputMessage();
	}
	return outputBuffer;
}

void Protocol::send(OutputMessage_ptr msg) const {
	if (auto connection = getConnection()) {
		connection->send(msg);
	}
}

void Protocol::disconnect() const {
	if (const auto connection = getConnection()) {
		connection->close();
	}
}

void Protocol::XTEA_transform(uint8_t* buffer, size_t messageLength, bool encrypt) const {
	constexpr uint32_t delta = 0x61C88647;
	size_t readPos = 0;
	const std::array<uint32_t, 4> newKey = key;

	std::array<std::array<uint32_t, 2>, 32> precachedControlSum;
	uint32_t sum = encrypt ? 0 : 0xC6EF3720;

	// Precompute control sums
	if (encrypt) {
		for (size_t i = 0; i < 32; ++i) {
			precachedControlSum[i][0] = sum + newKey[sum & 3];
			sum -= delta;
			precachedControlSum[i][1] = sum + newKey[(sum >> 11) & 3];
		}
	} else {
		for (size_t i = 0; i < 32; ++i) {
			precachedControlSum[i][0] = sum + newKey[(sum >> 11) & 3];
			sum += delta;
			precachedControlSum[i][1] = sum + newKey[sum & 3];
		}
	}

	while (readPos < messageLength) {
		std::array<uint8_t, 8> tempBuffer;
		if (std::memcpy(tempBuffer.data(), buffer + readPos, tempBuffer.size()) == nullptr) {
			g_logger().error("[{}] memcpy failed while preparing XTEA block", __FUNCTION__);
			return;
		}

		// Convert bytes to uint32_t considering little-endian order
		std::array<uint8_t, 4> bytes0;
		std::array<uint8_t, 4> bytes1;
		std::copy_n(tempBuffer.begin(), 4, bytes0.begin());
		std::copy_n(tempBuffer.begin() + 4, 4, bytes1.begin());

		uint32_t vData0 = std::bit_cast<uint32_t>(bytes0);
		uint32_t vData1 = std::bit_cast<uint32_t>(bytes1);

		if (encrypt) {
			for (size_t i = 0; i < 32; ++i) {
				vData0 += ((vData1 << 4 ^ vData1 >> 5) + vData1) ^ precachedControlSum[i][0];
				vData1 += ((vData0 << 4 ^ vData0 >> 5) + vData0) ^ precachedControlSum[i][1];
			}
		} else {
			for (size_t i = 0; i < 32; ++i) {
				vData1 -= ((vData0 << 4 ^ vData0 >> 5) + vData0) ^ precachedControlSum[i][0];
				vData0 -= ((vData1 << 4 ^ vData1 >> 5) + vData1) ^ precachedControlSum[i][1];
			}
		}

		// Convert vData back to bytes
		bytes0 = std::bit_cast<std::array<uint8_t, 4>>(vData0);
		bytes1 = std::bit_cast<std::array<uint8_t, 4>>(vData1);

		// Copy transformed bytes back to buffer
		std::copy_n(bytes0.begin(), 4, buffer + readPos);
		std::copy_n(bytes1.begin(), 4, buffer + readPos + 4);

		readPos += 8;
	}
}

void Protocol::XTEA_encrypt(OutputMessage &outputMessage) const {
	// Ensure the message length is a multiple of 8
	size_t paddingBytes = outputMessage.getLength() % 8;
	if (paddingBytes != 0) {
		outputMessage.addPaddingBytes(8 - paddingBytes);
	}

	uint8_t* buffer = outputMessage.getOutputBuffer();
	size_t messageLength = outputMessage.getLength();

	XTEA_transform(buffer, messageLength, true);
}

bool Protocol::XTEA_decrypt(NetworkMessage &msg) const {
	uint16_t msgLength = msg.getLength() - (checksumMethod == CHECKSUM_METHOD_NONE ? 2 : 6);
	uint8_t* buffer = msg.getBuffer() + msg.getBufferPosition();
	if ((msgLength % 8) != 0) {
		g_logger().error("XTEA_decrypt Failed - invalid block size: {}", msgLength);
		for (int i = 0; i < msgLength; ++i) {
			fmt::print("{:02X} ", buffer[i]);
		}
		fmt::print("\n");
		return false;
	}

	size_t messageLength = msgLength;

	XTEA_transform(buffer, messageLength, false);

	uint8_t paddingSize = msg.getByte();
	// A client only pads up to the next multiple of 8, so a real padding count is 0-7: the 15.40 client's
	// TGameserverNetworkPacketRawDataProcessor prepends 0, pads with random bytes while size % 8 != 0 and
	// writes back how many it added; OTClient writes 8 - size % 8 - 1. A higher count means the frame was not
	// encrypted with this connection's key. The inner-length check alone only refused a count larger than the
	// packet, so about (msgLength + 1) / 256 of such frames got through and ran as random commands.
	if (paddingSize > 7) {
		g_logger().error("XTEA_decrypt Failed - invalid padding: {} > 7 (length {}) from IP {}", paddingSize, msgLength, convertIPToString(getIP()));
		return false;
	}

	uint16_t innerLength = messageLength - paddingSize;
	if (innerLength + paddingSize > msgLength) {
		g_logger().error("XTEA_decrypt Failed - invalid inner length: {} + {} > {}", innerLength, paddingSize, msgLength);
		return false;
	}

	msg.setLength(messageLength - paddingSize);
	return true;
}

bool Protocol::RSA_decrypt(NetworkMessage &msg) {
	if ((msg.getLength() - msg.getBufferPosition()) < 128) {
		return false;
	}

	const auto charData = static_cast<char*>(static_cast<void*>(msg.getBuffer()));
	// Does not break strict aliasing
	g_RSA().decrypt(charData + msg.getBufferPosition());
	return (msg.getByte() == 0);
}

bool Protocol::isConnectionExpired() const {
	return connectionPtr.expired();
}

Connection_ptr Protocol::getConnection() const {
	return connectionPtr.lock();
}

uint32_t Protocol::getIP() const {
	if (const auto protocolConnection = getConnection()) {
		return protocolConnection->getIP();
	}

	return 0;
}

bool Protocol::compression(OutputMessage &outputMessage) const {
	if (checksumMethod != CHECKSUM_METHOD_SEQUENCE) {
		return false;
	}

	static thread_local auto compress_ptr = std::make_unique<ZStream>();
	static const auto &compress = compress_ptr;

	if (!compress->stream) {
		return false;
	}

	const auto outputMessageSize = outputMessage.getLength();
	if (outputMessageSize > NETWORKMESSAGE_MAXSIZE) {
		g_logger().error("[NetworkMessage::compression] - Exceded NetworkMessage max size: {}, actually size: {}", NETWORKMESSAGE_MAXSIZE, outputMessageSize);
		return false;
	}

	compress->stream->next_in = outputMessage.getOutputBuffer();
	compress->stream->avail_in = outputMessageSize;
	compress->stream->next_out = reinterpret_cast<Bytef*>(compress->buffer.data());
	compress->stream->avail_out = NETWORKMESSAGE_MAXSIZE;

	const int32_t ret = deflate(compress->stream.get(), Z_FINISH);
	if (ret != Z_OK && ret != Z_STREAM_END) {
		return false;
	}

	const auto totalSize = compress->stream->total_out;
	deflateReset(compress->stream.get());

	if (totalSize == 0) {
		return false;
	}

	outputMessage.reset();
	outputMessage.addBytes(compress->buffer.data(), totalSize);

	return true;
}

Protocol::ZStream::ZStream() noexcept {
	const int32_t compressionLevel = g_configManager().getNumber(COMPRESSION_LEVEL);
	if (compressionLevel <= 0) {
		return;
	}

	stream = std::make_unique<z_stream>();
	stream->zalloc = nullptr;
	stream->zfree = nullptr;
	stream->opaque = nullptr;

	if (deflateInit2(stream.get(), compressionLevel, Z_DEFLATED, -15, 9, Z_DEFAULT_STRATEGY) != Z_OK) {
		stream.reset();
		g_logger().error("[Protocol::enableCompression()] - Zlib deflateInit2 error: {}", (stream->msg ? stream->msg : " unknown error"));
	}
}
