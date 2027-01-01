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

#pragma once

#include <cstdint>

static constexpr auto SOFTWARE_NAME = "Crystal Server";
static constexpr auto SOFTWARE_VERSION = "4.2";
static constexpr auto GAME_UPDATE = "Winter Update 2026";

static constexpr auto AUTHENTICATOR_DIGITS = 6U;
static constexpr auto AUTHENTICATOR_PERIOD = 30U;

// SERVER_MAJOR_VERSION is the actual full version of the server, including minor and patch numbers.
// This is intended for internal use to identify the exact state of the server (release) software.
static constexpr auto CLIENT_VERSION = 1530;

// Accepted client build range. Login is gated on this range instead of an exact
// match, so allowing older or newer protocol to join (same protocol structure).
static constexpr auto CLIENT_VERSION_MIN = 1530;
static constexpr auto CLIENT_VERSION_MAX = 1540;

// First client build that uses the Winter Update 2026 message layouts: 15.33 was the
// test client, 15.40 the live build. Every message whose layout changed branches on
// ProtocolGame::isWinter2026(), so 15.30 clients keep the old layout.
static constexpr auto CLIENT_VERSION_WINTER = 1533;

// Upstream PR #1103 accepts only 1530/1533 by exact match. 15.40 must be accepted too or every
// login on the live client is refused, so the winter range is inclusive up to CLIENT_VERSION_MAX.
constexpr bool isSupportedClientVersion(int32_t clientVersion) {
	return clientVersion == CLIENT_VERSION || (clientVersion >= CLIENT_VERSION_WINTER && clientVersion <= CLIENT_VERSION_MAX);
}

#define CLIENT_VERSION_UPPER (CLIENT_VERSION / 100)
#define CLIENT_VERSION_LOWER (CLIENT_VERSION % 100)
