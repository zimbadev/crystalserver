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

#include "declarations.hpp"

#ifndef USE_PRECOMPILED_HEADERS
	#include <mysql/mysql.h>
	#include <atomic>
	#include <mutex>
	#include <utility>
	#include <vector>
#endif

class DBResult;
using DBResult_ptr = std::shared_ptr<DBResult>;

class Database {
public:
	static const size_t MAX_QUERY_SIZE = 8 * 1024 * 1024; // 8 Mb -- half the default MySQL max_allowed_packet size

	Database() = default;
	~Database();

	// Singleton - ensures we don't accidentally copy it.
	Database(const Database &) = delete;
	Database &operator=(const Database &) = delete;

	static Database &getInstance();

	bool connect();

	bool connect(const std::string* host, const std::string* user, const std::string* password, const std::string* database, uint32_t port, const std::string* sock, uint32_t poolSize = 4);

	/**
	 * @brief Creates a backup of the database.
	 *
	 * This function generates a backup of the database, with options for compression.
	 * The backup can be triggered periodically or during specific events like server loading.
	 *
	 * The backup operation will only execute if the configuration option `MYSQL_DB_BACKUP`
	 * is set to true in the `config.lua` file. If this configuration is disabled, the function
	 * will return without performing any action.
	 *
	 * @param compress Indicates whether the backup should be compressed.
	 * - If `compress` is true, the backup is created during an interval-based save, which occurs every 2 hours.
	 *   This helps prevent excessive growth in the number of backup files.
	 * - If `compress` is false, the backup is created during the global save, which is triggered once a day when the server loads.
	 */
	void createDatabaseBackup(bool compress) const;

	bool executeQuery(std::string_view query);

	DBResult_ptr storeQuery(std::string_view query);

	std::string escapeString(const std::string &s);

	std::string escapeBlob(const char* s, uint32_t length);

	uint64_t getLastInsertId();

	/**
	 * @brief Atomically executes an INSERT and returns the generated id in the same connection round-trip.
	 *
	 * Why this exists: with a connection pool, calling executeQuery() and then getLastInsertId()
	 * is NOT safe, because the second call may acquire a different connection from the pool
	 * (round-robin) and return that connection's LAST_INSERT_ID() — which is either 0 or, worse,
	 * the id of an unrelated INSERT that another thread happened to run on that connection.
	 *
	 * This method solves the problem by executing "INSERT ... ; SELECT LAST_INSERT_ID() AS id"
	 * in a single storeQuery() call, guaranteeing that the SELECT runs on the SAME connection
	 * as the INSERT. The connection is acquired once, both statements execute on that pinned
	 * connection, and the result is read before the connection is released to the pool.
	 *
	 * @return The generated id on success, or 0 on failure (caller must check).
	 *
	 * @note This MUST be used instead of executeQuery() + getLastInsertId() for any INSERT
	 * whose auto-increment id is consumed downstream (account/player creation, guild creation,
	 * market offers, house bids, statements, etc.).
	 */
	uint64_t insertAndGetId(std::string_view query);

	static const char* getClientVersion() {
		return mysql_get_client_info();
	}

	uint64_t getMaxPacketSize() const {
		return maxPacketSize;
	}

private:
	struct DBConnection {
		MYSQL* handle = nullptr;
		std::mutex mutex;
	};

	bool beginTransaction();
	bool rollback();
	bool commit();

	static bool isRecoverableError(unsigned int error);

	bool retryQuery(MYSQL* handle, std::string_view query, int retries);

	// Acquire a connection from the pool (mutex locked on return).
	// If inside a transaction, returns the pinned connection (mutex already locked).
	DBConnection* getConnection();

	// Release a connection back to the pool (unlocks mutex).
	// If the connection is pinned by a transaction, does nothing.
	void putConnection(DBConnection* conn);

	std::vector<std::unique_ptr<DBConnection>> connections;
	std::atomic<size_t> nextIndex { 0 };
	uint64_t maxPacketSize = 1048576;

	static thread_local DBConnection* tls_pinnedConnection;

	friend class DBTransaction;
};

constexpr auto g_database = Database::getInstance;

class DBResult {
public:
	explicit DBResult(MYSQL_RES* res);
	~DBResult();

	// Non copyable
	DBResult(const DBResult &) = delete;
	DBResult &operator=(const DBResult &) = delete;

	template <typename T>
	T getNumber(const std::string &s) const {
		auto it = listNames.find(s);
		if (it == listNames.end()) {
			g_logger().error("[DBResult::getNumber] - Column '{}' doesn't exist in the result set", s);
			return T();
		}

		if (row[it->second] == nullptr) {
			return T();
		}

		T data {};
		try {
			// Check if the type T is a enum
			if constexpr (std::is_enum_v<T>) {
				using underlying_type = std::underlying_type_t<T>;
				underlying_type value = 0;
				if constexpr (std::is_signed_v<underlying_type>) {
					value = static_cast<underlying_type>(std::stoll(row[it->second]));
				} else {
					value = static_cast<underlying_type>(std::stoull(row[it->second]));
				}
				return static_cast<T>(value);
			}
			// Check if the type T is signed or unsigned
			if constexpr (std::is_signed_v<T>) {
				// Dispatch on width, not on exact type: int64_t is `long` on LP64 (Linux)
				// but `long long` on macOS, so `long`/`time_t` matches neither there.
				if constexpr (std::is_integral_v<T> && sizeof(T) <= sizeof(int32_t)) {
					data = static_cast<T>(std::stol(row[it->second]));
				} else if constexpr (std::is_integral_v<T> && sizeof(T) <= sizeof(long long)) {
					data = static_cast<T>(std::stoll(row[it->second]));
				} else {
					// Throws exception indicating that type T is invalid
					g_logger().error("Invalid signed type T");
				}
			} else if (std::is_same<T, bool>::value) {
				data = static_cast<T>(std::stoi(row[it->second]));
			} else {
				// Dispatch on width, not on exact type (see the signed branch above).
				if constexpr (std::is_integral_v<T> && sizeof(T) <= sizeof(uint32_t)) {
					data = static_cast<T>(std::stoul(row[it->second]));
				} else if constexpr (std::is_integral_v<T> && sizeof(T) <= sizeof(unsigned long long)) {
					data = static_cast<T>(std::stoull(row[it->second]));
				} else {
					// Send log indicating that type T is invalid
					g_logger().error("Column '{}' has an invalid unsigned T is invalid", s);
				}
			}
		} catch (std::invalid_argument &e) {
			// Value of string is invalid
			g_logger().error("Column '{}' has an invalid value set, error code: {}", s, e.what());
			data = T();
		} catch (std::out_of_range &e) {
			// Value of string is too large to fit the range allowed by type T
			g_logger().error("Column '{}' has a value out of range, error code: {}", s, e.what());
			data = T();
		}

		return data;
	}

	std::string getString(const std::string &s) const;
	const char* getStream(const std::string &s, unsigned long &size) const;
	static uint8_t getU8FromString(const std::string &string, const std::string &function);
	static int8_t getInt8FromString(const std::string &string, const std::string &function);

	size_t countResults() const;
	bool hasNext() const;
	bool next();

private:
	MYSQL_RES* handle;
	MYSQL_ROW row;

	std::map<std::string_view, size_t> listNames;

	friend class Database;
};

/**
 * INSERT statement.
 */
class DBInsert {
public:
	explicit DBInsert(std::string query);
	void upsert(const std::vector<std::string> &columns);
	bool addRow(std::string_view row);
	bool addRow(std::ostringstream &row);
	bool execute();

private:
	std::vector<std::string> upsertColumns;
	std::string query;
	std::string values;
	size_t length;
};

class DBTransaction {
public:
	explicit DBTransaction() = default;

	// RAII safety net: any path that leaves the scope between begin() and commit() -- an early return, a
	// throw that is not a std::exception -- would otherwise keep its pool connection pinned and locked for
	// the rest of uptime (see db_transaction_connection_leak). rollback() no-ops unless the state is
	// STATE_START, so committed and rolled-back transactions are unaffected.
	~DBTransaction() {
		if (state == STATE_START) {
			try {
				rollback();
			} catch (...) {
			}
		}
	}

	// non-copyable
	DBTransaction(const DBTransaction &) = delete;
	DBTransaction &operator=(const DBTransaction &) = delete;

	// non-movable
	DBTransaction(const DBTransaction &&) = delete;
	DBTransaction &operator=(const DBTransaction &&) = delete;

	template <typename Func>
	static bool executeWithinTransaction(const Func &toBeExecuted) {
		// The callback used to run BEFORE the BEGIN (each query auto-committed, then an empty
		// BEGIN/COMMIT), and a callback returning false was reported as success. (upstream #1092)
		return executeWithinTransactionRollbackOnFailure(toBeExecuted);
	}

	template <typename Func>
	static bool executeWithinTransactionRollbackOnFailure(const Func &callback) {
		DBTransaction transaction;
		try {
			if (!transaction.begin()) {
				g_logger().error("[{}] Failed to begin transaction", __FUNCTION__);
				return false;
			}

			if (!callback()) {
				transaction.rollback();
				return false;
			}

			return transaction.commit();
		} catch (const std::exception &exception) {
			transaction.rollback();
			g_logger().error("[{}] Error occurred during transaction, error: {}", __FUNCTION__, exception.what());
			return false;
		}
	}

private:
	bool begin() {
		// Ensure that the transaction has not already been started
		if (state != STATE_NO_START) {
			return false;
		}

		try {
			// Start the transaction
			state = STATE_START;
			if (!Database::getInstance().beginTransaction()) {
				// nothing was pinned: do not let rollback() (or the destructor) act on a transaction that never began
				state = STATE_NO_START;
				return false;
			}
			return true;
		} catch (const std::exception &exception) {
			// An error occurred while starting the transaction
			state = STATE_NO_START;
			g_logger().error("[{}] An error occurred while starting the transaction, error: {}", __FUNCTION__, exception.what());
			return false;
		}
	}

	void rollback() {
		// Ensure that the transaction has been started
		if (state != STATE_START) {
			return;
		}

		try {
			// Rollback the transaction
			state = STATE_NO_START;
			Database::getInstance().rollback();
		} catch (const std::exception &exception) {
			// An error occurred while rolling back the transaction
			g_logger().error("[{}] An error occurred while rolling back the transaction, error: {}", __FUNCTION__, exception.what());
		}
	}

	bool commit() {
		// Ensure that the transaction has been started
		if (state != STATE_START) {
			g_logger().error("Transaction not started");
			return false;
		}

		try {
			// Commit the transaction
			state = STATE_COMMIT;
			if (!Database::getInstance().commit()) {
				// Database::commit() already released the pinned connection on failure
				state = STATE_NO_START;
				return false;
			}
			return true;
		} catch (const std::exception &exception) {
			// An error occurred while committing the transaction
			state = STATE_NO_START;
			g_logger().error("[{}] An error occurred while committing the transaction, error: {}", __FUNCTION__, exception.what());
			return false;
		}
	}

	bool isStarted() const {
		return state == STATE_START;
	}
	bool isCommitted() const {
		return state == STATE_COMMIT;
	}
	bool isRolledBack() const {
		return state == STATE_NO_START;
	}

	TransactionStates_t state = STATE_NO_START;
};

class DatabaseException : public std::exception {
public:
	explicit DatabaseException(std::string message) :
		message(std::move(message)) { }

	const char* what() const noexcept override {
		return message.c_str();
	}

private:
	std::string message;
};
