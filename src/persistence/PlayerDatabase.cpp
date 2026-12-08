#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "PlayerDatabase.h"
#include "sqlite3.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cwchar>

namespace skyline {
namespace {

#ifndef SKYLINE_PROFILE_SCHEMA_VERSION
#define SKYLINE_PROFILE_SCHEMA_VERSION 4
#endif
static const int kProfileSchemaVersion = SKYLINE_PROFILE_SCHEMA_VERSION;
static const int kMinimumProfileSchemaVersion = 1;
static const int kAppearanceColorCount = 6;

static std::string sqliteError(sqlite3* db, const char* action) {
    std::string message = action ? action : "SQLite operation failed";
    if (db) {
        message += ": ";
        message += sqlite3_errmsg(db);
    }
    return message;
}

static bool executeSql(sqlite3* db, const char* sql, std::string& error) {
    char* detail = nullptr;
    const int result = sqlite3_exec(db, sql, nullptr, nullptr, &detail);
    if (result == SQLITE_OK) return true;
    error = detail ? detail : sqliteError(db, "SQLite statement failed");
    if (detail) sqlite3_free(detail);
    return false;
}

class Statement {
public:
    Statement(sqlite3* db, const char* sql, std::string& error) : statement_(nullptr) {
        const int result = sqlite3_prepare_v2(db, sql, -1, &statement_, nullptr);
        if (result != SQLITE_OK) {
            error = sqliteError(db, "Could not prepare database statement");
            statement_ = nullptr;
        }
    }
    ~Statement() { if (statement_) sqlite3_finalize(statement_); }
    Statement(const Statement&) = delete;
    Statement& operator=(const Statement&) = delete;
    sqlite3_stmt* get() const { return statement_; }
    bool valid() const { return statement_ != nullptr; }
private:
    sqlite3_stmt* statement_;
};

class Transaction {
public:
    Transaction(sqlite3* db, std::string& error) : db_(db), active_(false), error_(error) {
        active_ = executeSql(db_, "BEGIN IMMEDIATE", error_);
    }
    ~Transaction() {
        if (active_) {
            std::string ignored;
            executeSql(db_, "ROLLBACK", ignored);
        }
    }
    bool active() const { return active_; }
    bool Commit() {
        if (!active_) return false;
        if (!executeSql(db_, "COMMIT", error_)) return false;
        active_ = false;
        return true;
    }
private:
    sqlite3* db_;
    bool active_;
    std::string& error_;
};

static bool bindText(sqlite3* db, sqlite3_stmt* statement, int index,
                     const std::string& value, std::string& error) {
    if (sqlite3_bind_text(statement, index, value.c_str(), (int)value.size(), SQLITE_TRANSIENT) == SQLITE_OK) return true;
    error = sqliteError(db, "Could not bind database text");
    return false;
}

static bool bindInt(sqlite3* db, sqlite3_stmt* statement, int index,
                    int value, std::string& error) {
    if (sqlite3_bind_int(statement, index, value) == SQLITE_OK) return true;
    error = sqliteError(db, "Could not bind database integer");
    return false;
}

static bool validAppearanceColor(int value) {
    return value == -1 || (value >= 0 && value < kAppearanceColorCount);
}

static bool bindDouble(sqlite3* db, sqlite3_stmt* statement, int index,
                       double value, std::string& error) {
    if (sqlite3_bind_double(statement, index, value) == SQLITE_OK) return true;
    error = sqliteError(db, "Could not bind database number");
    return false;
}

static std::string columnText(sqlite3_stmt* statement, int column) {
    const unsigned char* value = sqlite3_column_text(statement, column);
    return value ? reinterpret_cast<const char*>(value) : std::string();
}

static bool stepDone(sqlite3* db, sqlite3_stmt* statement, std::string& error) {
    const int result = sqlite3_step(statement);
    if (result == SQLITE_DONE) return true;
    error = sqliteError(db, "Could not save profile data");
    return false;
}

static bool findMission(const std::vector<MissionDefinition>& missions,
                        const std::string& missionId, size_t& index) {
    for (size_t i = 0; i < missions.size(); ++i) {
        if (missions[i].missionId == missionId) {
            index = i;
            return true;
        }
    }
    return false;
}

static bool makeDatabaseDirectory(std::wstring& path, std::string& error) {
    wchar_t localAppData[MAX_PATH] = {};
    const DWORD length = GetEnvironmentVariableW(L"LOCALAPPDATA", localAppData, MAX_PATH);
    if (length == 0 || length >= MAX_PATH) {
        error = "Windows did not provide a usable LOCALAPPDATA folder. Profile data was not opened.";
        return false;
    }

    std::wstring directory(localAppData, length);
    directory += L"\\SkylineDuet3D";
    if (!CreateDirectoryW(directory.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) {
        error = "Could not create the Skyline Duet 3D profile folder in Local AppData.";
        return false;
    }
    const DWORD attributes = GetFileAttributesW(directory.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
        error = "The Skyline Duet 3D Local AppData path is not a directory.";
        return false;
    }
    path = directory + L"\\profiles.sqlite3";
    return true;
}

static std::wstring makeCorruptBackup(sqlite3* db, const std::wstring& databasePath) {
    if (db) sqlite3_close_v2(db);
    SYSTEMTIME now = {};
    GetLocalTime(&now);
    const auto pad = [](unsigned int value, size_t digits) {
        wchar_t buffer[16] = {};
        size_t position = sizeof(buffer) / sizeof(buffer[0]);
        do {
            buffer[--position] = (wchar_t)(L'0' + (value % 10));
            value /= 10;
        } while (value != 0 && position > 0);
        std::wstring text(&buffer[position], sizeof(buffer) / sizeof(buffer[0]) - position);
        while (text.size() < digits) text.insert(text.begin(), L'0');
        return text;
    };
    const std::wstring suffix = L".corrupt-" + pad(now.wYear, 4) + pad(now.wMonth, 2) +
        pad(now.wDay, 2) + L"-" + pad(now.wHour, 2) + pad(now.wMinute, 2) +
        pad(now.wSecond, 2) + L".bak";
    std::wstring backup = databasePath + suffix;
    if (CopyFileW(databasePath.c_str(), backup.c_str(), TRUE)) return backup;
    return std::wstring();
}

static bool readScalarInt(sqlite3* db, const char* sql, int& value, std::string& error) {
    Statement statement(db, sql, error);
    if (!statement.valid()) return false;
    const int result = sqlite3_step(statement.get());
    if (result != SQLITE_ROW) {
        error = sqliteError(db, "Could not read database metadata");
        return false;
    }
    value = sqlite3_column_int(statement.get(), 0);
    return true;
}

static std::string normalizeSchemaSql(const std::string& sql) {
    std::string normalized;
    normalized.reserve(sql.size());
    for (unsigned char character : sql) {
        if (!std::isspace(character)) normalized.push_back((char)std::tolower(character));
    }
    while (!normalized.empty() && normalized.back() == ';') normalized.pop_back();
    return normalized;
}

static bool validateKnownSchema(sqlite3* db, int version, std::string& error) {
    const char* schemaOneQueries[] = {
        "SELECT game_id,player_name,age,created_at,last_played_at FROM player_profiles LIMIT 0",
        "SELECT game_id,token_balance FROM player_profile_state LIMIT 0",
        "SELECT game_id,runner_id,upgrade_id,level FROM player_upgrades LIMIT 0",
        "SELECT game_id,mission_id,status,best_distance,completion_count,best_stars,completed_at "
            "FROM mission_progress LIMIT 0",
        "SELECT game_id,achievement_id,mission_id,achievement_value,earned_at FROM player_achievements LIMIT 0",
        "SELECT game_id,run_id,mission_id,distance,stars,completed_at FROM mission_completion_events LIMIT 0"
    };
    const char* schemaTwoQueries[] = {
        "SELECT game_id,player_name,age,created_at,last_played_at FROM player_profiles LIMIT 0",
        "SELECT game_id,token_balance FROM player_profile_state LIMIT 0",
        "SELECT game_id,runner_id,upgrade_id,level FROM player_upgrades LIMIT 0",
        "SELECT game_id,mission_id,status,best_distance,completion_count,best_stars,attempts,failures,"
            "checkpoints,retries,best_completion_time,best_collectibles,best_score,assistance_used,completed_at "
            "FROM mission_progress LIMIT 0",
        "SELECT game_id,achievement_id,mission_id,achievement_value,earned_at FROM player_achievements LIMIT 0",
        "SELECT game_id,run_id,mission_id,distance,stars,completion_time,collectibles,score,assistance_used,"
            "completed_at FROM mission_completion_events LIMIT 0"
    };
    const char* schemaFourProfileStateQuery =
        "SELECT game_id,token_balance,naya_hair_color,naya_outfit_color,sol_hair_color,sol_outfit_color "
        "FROM player_profile_state LIMIT 0";
    const size_t coreQueryCount = sizeof(schemaTwoQueries) / sizeof(schemaTwoQueries[0]);
    const char* const* coreQueries = version == 1 ? schemaOneQueries : schemaTwoQueries;
    for (size_t i = 0; i < coreQueryCount; ++i) {
        const char* query = (version >= 4 && i == 1) ? schemaFourProfileStateQuery : coreQueries[i];
        Statement statement(db, query, error);
        if (!statement.valid()) {
            error = "The profile database does not match the known schema " + std::to_string(version) +
                " layout. Its contents were left untouched.";
            return false;
        }
    }

    int tableCount = 0;
    int customIndexCount = 0;
    int viewCount = 0;
    int triggerCount = 0;
    if (!readScalarInt(db,
            "SELECT COUNT(*) FROM sqlite_master WHERE type='table' AND name NOT LIKE 'sqlite_%'",
            tableCount, error) ||
        !readScalarInt(db,
            "SELECT COUNT(*) FROM sqlite_master WHERE type='index' AND sql IS NOT NULL",
            customIndexCount, error) ||
        !readScalarInt(db,
            "SELECT COUNT(*) FROM sqlite_master WHERE type='view' AND name NOT LIKE 'sqlite_%'",
            viewCount, error) ||
        !readScalarInt(db,
            "SELECT COUNT(*) FROM sqlite_master WHERE type='trigger' AND name NOT LIKE 'sqlite_%'",
            triggerCount, error)) return false;

    const int expectedTableCount = version >= 3 ? 7 : 6;
    if (tableCount != expectedTableCount || customIndexCount != 2 || viewCount != 0 || triggerCount != 0) {
        error = "The profile database contains schema objects outside the recognized schema " +
            std::to_string(version) + " layout. Its contents were left untouched.";
        return false;
    }

    if (version >= 3) {
        const char* skillMemoryQuery =
            "SELECT game_id,skill_id,introduced,practice_opportunities,practice_successes,hints_requested,"
            "transfer_opportunities,transfer_successes,introduction_mission_id,practice_mission_id,"
            "transfer_mission_id,updated_at FROM player_skill_memory LIMIT 0";
        Statement skillMemory(db, skillMemoryQuery, error);
        if (!skillMemory.valid()) {
            error = "The profile schema is missing its recognized player skill-memory table. "
                "Its contents were left untouched.";
            return false;
        }
        Statement createSql(db,
            "SELECT sql FROM sqlite_master WHERE type='table' AND name='player_skill_memory'", error);
        if (!createSql.valid() || sqlite3_step(createSql.get()) != SQLITE_ROW) {
            error = "Player skill-memory metadata could not be validated. Its contents were left untouched.";
            return false;
        }
        const std::string expectedCreateSql =
            "CREATE TABLE player_skill_memory("
            " game_id TEXT NOT NULL REFERENCES player_profiles(game_id) ON DELETE CASCADE,"
            " skill_id TEXT NOT NULL,"
            " introduced INTEGER NOT NULL DEFAULT 0 CHECK(introduced IN (0,1)),"
            " practice_opportunities INTEGER NOT NULL DEFAULT 0 CHECK(practice_opportunities BETWEEN 0 AND 1000000),"
            " practice_successes INTEGER NOT NULL DEFAULT 0 CHECK(practice_successes BETWEEN 0 AND practice_opportunities),"
            " hints_requested INTEGER NOT NULL DEFAULT 0 CHECK(hints_requested BETWEEN 0 AND 1000000),"
            " transfer_opportunities INTEGER NOT NULL DEFAULT 0 CHECK(transfer_opportunities BETWEEN 0 AND 1000000),"
            " transfer_successes INTEGER NOT NULL DEFAULT 0 CHECK(transfer_successes BETWEEN 0 AND transfer_opportunities),"
            " introduction_mission_id TEXT NOT NULL DEFAULT '',"
            " practice_mission_id TEXT NOT NULL DEFAULT '',"
            " transfer_mission_id TEXT NOT NULL DEFAULT '',"
            " updated_at TEXT NOT NULL,"
            " PRIMARY KEY(game_id,skill_id)"
            ");";
        if (normalizeSchemaSql(columnText(createSql.get(), 0)) != normalizeSchemaSql(expectedCreateSql)) {
            error = "Player skill-memory metadata differs from the recognized additive layout. "
                "Its contents were left untouched.";
            return false;
        }
    }
    if (version >= 4) {
        Statement appearanceState(db,
            "SELECT naya_hair_color,naya_outfit_color,sol_hair_color,sol_outfit_color "
            "FROM player_profile_state LIMIT 0", error);
        if (!appearanceState.valid()) {
            error = "Schema 4 is missing its recognized per-character appearance fields. "
                "Its contents were left untouched.";
            return false;
        }
    }
    return true;
}

static bool createVerifiedMigrationBackup(sqlite3* source, const std::wstring& databasePath,
                                          int sourceVersion, std::wstring& backupPath,
                                          std::string& error) {
    const size_t separator = databasePath.find_last_of(L"\\/");
    if (separator == std::wstring::npos) {
        error = "Could not resolve a backup directory for the profile database.";
        return false;
    }
    const std::wstring backupDirectory = databasePath.substr(0, separator) + L"\\backups";
    if (!CreateDirectoryW(backupDirectory.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) {
        error = "Could not create the profile database backup directory.";
        return false;
    }
    const DWORD directoryAttributes = GetFileAttributesW(backupDirectory.c_str());
    if (directoryAttributes == INVALID_FILE_ATTRIBUTES ||
        (directoryAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
        error = "The profile database backup path is not a directory.";
        return false;
    }

    SYSTEMTIME now = {};
    GetLocalTime(&now);
    const auto pad = [](unsigned int value, size_t digits) {
        wchar_t buffer[16] = {};
        size_t position = sizeof(buffer) / sizeof(buffer[0]);
        do {
            buffer[--position] = (wchar_t)(L'0' + (value % 10));
            value /= 10;
        } while (value != 0 && position > 0);
        std::wstring text(&buffer[position], sizeof(buffer) / sizeof(buffer[0]) - position);
        while (text.size() < digits) text.insert(text.begin(), L'0');
        return text;
    };
    for (unsigned int attempt = 0; attempt < 100; ++attempt) {
        const std::wstring filename = L"profiles-schema-" + pad((unsigned int)sourceVersion, 1) +
            L"-backup-" + pad(now.wYear, 4) + pad(now.wMonth, 2) + pad(now.wDay, 2) + L"-" +
            pad(now.wHour, 2) + pad(now.wMinute, 2) + pad(now.wSecond, 2) + L"-" +
            pad(now.wMilliseconds, 3) + L"-" + pad(attempt, 2) + L".sqlite3";
        const std::wstring candidate = backupDirectory + L"\\" + filename;
        HANDLE reservation = CreateFileW(candidate.c_str(), GENERIC_WRITE, 0, nullptr,
                                         CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (reservation == INVALID_HANDLE_VALUE) {
            if (GetLastError() == ERROR_FILE_EXISTS || GetLastError() == ERROR_ALREADY_EXISTS) continue;
            error = "Could not reserve a new profile database backup file.";
            return false;
        }
        CloseHandle(reservation);

        sqlite3* destination = nullptr;
        int result = sqlite3_open16(candidate.c_str(), &destination);
        if (result == SQLITE_OK && destination) {
            sqlite3_extended_result_codes(destination, 1);
            sqlite3_busy_timeout(destination, 5000);
            sqlite3_backup* backup = sqlite3_backup_init(destination, "main", source, "main");
            if (!backup) {
                result = sqlite3_errcode(destination);
            } else {
                unsigned int busyRetries = 0;
                for (;;) {
                    result = sqlite3_backup_step(backup, -1);
                    if (result == SQLITE_BUSY || result == SQLITE_LOCKED) {
                        if (busyRetries++ >= 20) break;
                        Sleep(50);
                        continue;
                    }
                    if (result == SQLITE_OK) {
                        busyRetries = 0;
                        continue;
                    }
                    break;
                }
                const int finishResult = sqlite3_backup_finish(backup);
                if (result == SQLITE_DONE && finishResult != SQLITE_OK) result = finishResult;
                else if (result == SQLITE_DONE) result = SQLITE_OK;
            }
        }
        if (destination) sqlite3_close_v2(destination);
        if (result != SQLITE_OK) {
            DeleteFileW(candidate.c_str());
            error = "SQLite could not create the pre-migration backup (code " +
                std::to_string(result) + "). The original database was not changed.";
            return false;
        }

        sqlite3* verification = nullptr;
        result = sqlite3_open16(candidate.c_str(), &verification);
        bool valid = result == SQLITE_OK && verification != nullptr;
        if (valid) {
            std::string verifyError;
            {
                Statement integrity(verification, "PRAGMA quick_check", verifyError);
                valid = integrity.valid() && sqlite3_step(integrity.get()) == SQLITE_ROW &&
                    columnText(integrity.get(), 0) == "ok";
            }
            int backupVersion = -1;
            valid = valid && readScalarInt(verification, "PRAGMA user_version", backupVersion, verifyError) &&
                backupVersion == sourceVersion;
        }
        if (verification) sqlite3_close_v2(verification);
        if (!valid) {
            DeleteFileW(candidate.c_str());
            error = "The pre-migration backup failed validation. The original database was not changed.";
            return false;
        }
        backupPath = candidate;
        return true;
    }
    error = "Could not find a new filename for the profile database backup.";
    return false;
}

} // namespace

PlayerDatabase::PlayerDatabase()
    : db_(nullptr), detectedSchemaVersion_(-1), schemaVersion_(-1),
      lastSqliteErrorCode_(0), recoveryAttempted_(false), mutationCommitted_(false) {}

PlayerDatabase::~PlayerDatabase() {
    Close();
}

bool PlayerDatabase::DefaultLocalAppDataPath(std::wstring& path, std::string& error) {
    return makeDatabaseDirectory(path, error);
}

bool PlayerDatabase::NormalizeAndValidateName(const std::string& input,
                                              std::string& normalized,
                                              std::string& error) {
    size_t first = 0;
    size_t last = input.size();
    while (first < last && std::isspace((unsigned char)input[first])) ++first;
    while (last > first && std::isspace((unsigned char)input[last - 1])) --last;
    normalized.assign(input, first, last - first);
    if (normalized.empty()) {
        error = "Enter a player name.";
        return false;
    }
    if (normalized.size() > 32) {
        error = "Player names must be 32 characters or fewer.";
        return false;
    }
    for (unsigned char character : normalized) {
        const bool allowed = (character >= 'A' && character <= 'Z') ||
                             (character >= 'a' && character <= 'z') ||
                             (character >= '0' && character <= '9') ||
                             character == ' ' || character == '-' ||
                             character == '_' || character == '\'' ||
                             character == '.';
        if (!allowed) {
            error = "Use letters, numbers, spaces, apostrophes, hyphens, underscores, or periods in the player name.";
            return false;
        }
    }
    return true;
}

bool PlayerDatabase::ValidateAge(int age, std::string& error) {
    if (age < 1 || age > 120) {
        error = "Enter a whole-number age from 1 to 120.";
        return false;
    }
    return true;
}

bool PlayerDatabase::OpenLocalAppData(std::string& error) {
    std::wstring path;
    if (!DefaultLocalAppDataPath(path, error)) {
        initializationStage_ = "resolve_path_failed";
        compatibilityDecision_ = "path_unavailable";
        return false;
    }
    return Open(path, error);
}

bool PlayerDatabase::Open(const std::wstring& path, std::string& error) {
    Close();
    databasePath_ = path;
    lastBackupPath_.clear();
    detectedSchemaVersion_ = -1;
    schemaVersion_ = -1;
    lastSqliteErrorCode_ = 0;
    initializationStage_ = "sqlite_open";
    compatibilityDecision_.clear();
    backupResult_ = "not_attempted";
    recoveryAttempted_ = false;
    mutationCommitted_ = false;

    const int openResult = sqlite3_open16(path.c_str(), &db_);
    if (openResult != SQLITE_OK) {
        lastSqliteErrorCode_ = db_ ? sqlite3_extended_errcode(db_) : openResult;
        error = sqliteError(db_, "Could not open the local player database");
        if (db_) {
            if (lastSqliteErrorCode_ == SQLITE_CORRUPT || lastSqliteErrorCode_ == SQLITE_NOTADB) {
                recoveryAttempted_ = true;
                const std::wstring backup = makeCorruptBackup(db_, path);
                db_ = nullptr;
                if (!backup.empty()) {
                    lastBackupPath_ = backup;
                    backupResult_ = "recovery_copy_unverified";
                    error += ". The original was left untouched; an unverified recovery copy was saved beside it.";
                } else {
                    backupResult_ = "recovery_copy_failed";
                }
            } else {
                sqlite3_close_v2(db_);
                db_ = nullptr;
            }
        }
        initializationStage_ = "sqlite_open_failed";
        compatibilityDecision_ = (lastSqliteErrorCode_ == SQLITE_CORRUPT ||
                                  lastSqliteErrorCode_ == SQLITE_NOTADB)
            ? "database_unreadable" : "open_failed";
        return false;
    }

    sqlite3_extended_result_codes(db_, 1);
    sqlite3_busy_timeout(db_, 5000);
    const auto fail = [this]() {
        if (db_) {
            const int extended = sqlite3_extended_errcode(db_);
            if (extended != SQLITE_OK) lastSqliteErrorCode_ = extended;
        }
        if (compatibilityDecision_.empty()) compatibilityDecision_ = "initialization_failed";
        Close();
        return false;
    };

    initializationStage_ = "configure_foreign_keys";
    if (!Execute("PRAGMA foreign_keys=ON", error)) return fail();

    initializationStage_ = "integrity_check";
    bool integrityOk = false;
    {
        Statement integrity(db_, "PRAGMA quick_check", error);
        if (!integrity.valid()) {
            const std::string readError = error;
            recoveryAttempted_ = true;
            const std::wstring backup = makeCorruptBackup(db_, path);
            db_ = nullptr;
            error = "The profile database could not be read (" + readError + "). The original was left untouched.";
            if (!backup.empty()) {
                lastBackupPath_ = backup;
                backupResult_ = "recovery_copy_unverified";
                error += " An unverified recovery copy was saved beside the database.";
            } else {
                backupResult_ = "recovery_copy_failed";
            }
            initializationStage_ = "integrity_check_failed";
            compatibilityDecision_ = "database_unreadable";
            lastSqliteErrorCode_ = SQLITE_CORRUPT;
            return false;
        }
        const int integrityResult = sqlite3_step(integrity.get());
        const std::string integrityText = integrityResult == SQLITE_ROW ? columnText(integrity.get(), 0) : std::string();
        integrityOk = integrityResult == SQLITE_ROW && integrityText == "ok";
    }
    if (!integrityOk) {
        recoveryAttempted_ = true;
        const std::wstring backup = makeCorruptBackup(db_, path);
        db_ = nullptr;
        error = "The profile database failed its integrity check. The original was not replaced.";
        if (!backup.empty()) {
            lastBackupPath_ = backup;
            backupResult_ = "recovery_copy_unverified";
            error += " An unverified recovery copy was saved beside the database.";
        } else {
            backupResult_ = "recovery_copy_failed";
        }
        initializationStage_ = "integrity_check_failed";
        compatibilityDecision_ = "database_integrity_failed";
        lastSqliteErrorCode_ = SQLITE_CORRUPT;
        return false;
    }

    initializationStage_ = "read_schema_metadata";
    int schemaVersion = 0;
    if (!readScalarInt(db_, "PRAGMA user_version", schemaVersion, error)) {
        return fail();
    }
    detectedSchemaVersion_ = schemaVersion;
    schemaVersion_ = schemaVersion;
    int userObjectCount = 0;
    if (!readScalarInt(db_,
            "SELECT COUNT(*) FROM sqlite_master WHERE type IN ('table','index','view','trigger') "
            "AND name NOT LIKE 'sqlite_%'", userObjectCount, error)) {
        return fail();
    }
    initializationStage_ = "source_foreign_key_check";
    {
        Statement foreignKeys(db_, "PRAGMA foreign_key_check", error);
        if (!foreignKeys.valid()) return fail();
        if (sqlite3_step(foreignKeys.get()) != SQLITE_DONE) {
            compatibilityDecision_ = "foreign_key_validation_failed";
            error = "The profile database contains inconsistent profile references. It was left unchanged.";
            lastSqliteErrorCode_ = SQLITE_CONSTRAINT_FOREIGNKEY;
            return fail();
        }
    }
    if (schemaVersion > kProfileSchemaVersion) {
        compatibilityDecision_ = "unsupported_newer_schema";
        initializationStage_ = "schema_compatibility_rejected";
        error = "Saved profile data uses schema " + std::to_string(schemaVersion) +
            ", which this build does not support. The original database was left unchanged. "
            "This build supports profile schemas " + std::to_string(kMinimumProfileSchemaVersion) +
            " through " + std::to_string(kProfileSchemaVersion) + "; launch a compatible Skyline Duet 3D update.";
        return fail();
    }
    if (schemaVersion < 0) {
        compatibilityDecision_ = "invalid_schema_metadata";
        initializationStage_ = "schema_compatibility_rejected";
        error = "The profile database has invalid schema metadata. Its contents were left untouched.";
        return fail();
    }
    if (schemaVersion == 0 && userObjectCount > 0) {
        compatibilityDecision_ = "unversioned_database_objects";
        initializationStage_ = "schema_compatibility_rejected";
        error = "The profile database has unversioned tables. It was left untouched to protect existing data.";
        return fail();
    }

    bool newlyInitialized = false;
    if (schemaVersion == 0) {
        compatibilityDecision_ = "first_launch_initialize";
        initializationStage_ = "initialize_schema_2";
        Transaction transaction(db_, error);
        if (!transaction.active()) {
            return fail();
        }
        const char* schemaSql =
            "CREATE TABLE player_profiles("
            " game_id TEXT PRIMARY KEY NOT NULL,"
            " player_name TEXT NOT NULL CHECK(length(player_name) BETWEEN 1 AND 32),"
            " age INTEGER NOT NULL CHECK(age BETWEEN 1 AND 120),"
            " created_at TEXT NOT NULL,"
            " last_played_at TEXT NOT NULL"
            ");"
            "CREATE TABLE player_profile_state("
            " game_id TEXT PRIMARY KEY NOT NULL REFERENCES player_profiles(game_id) ON DELETE CASCADE,"
            " token_balance INTEGER NOT NULL DEFAULT 0 CHECK(token_balance BETWEEN 0 AND 1000000000)"
            ");"
            "CREATE TABLE player_upgrades("
            " game_id TEXT NOT NULL REFERENCES player_profiles(game_id) ON DELETE CASCADE,"
            " runner_id TEXT NOT NULL CHECK(runner_id IN ('Naya','Sol')),"
            " upgrade_id TEXT NOT NULL CHECK(upgrade_id IN ('speed','stamina','focus','sync','glow')),"
            " level INTEGER NOT NULL CHECK(level BETWEEN 0 AND 99),"
            " PRIMARY KEY(game_id,runner_id,upgrade_id)"
            ");"
            "CREATE TABLE mission_progress("
            " game_id TEXT NOT NULL REFERENCES player_profiles(game_id) ON DELETE CASCADE,"
            " mission_id TEXT NOT NULL,"
            " status TEXT NOT NULL CHECK(status IN ('locked','unlocked','in_progress','completed')),"
            " best_distance REAL NOT NULL DEFAULT 0 CHECK(best_distance >= 0),"
            " completion_count INTEGER NOT NULL DEFAULT 0 CHECK(completion_count >= 0),"
            " best_stars INTEGER NOT NULL DEFAULT 0 CHECK(best_stars BETWEEN 0 AND 3),"
            " attempts INTEGER NOT NULL DEFAULT 0 CHECK(attempts >= 0),"
            " failures INTEGER NOT NULL DEFAULT 0 CHECK(failures >= 0),"
            " checkpoints INTEGER NOT NULL DEFAULT 0 CHECK(checkpoints >= 0),"
            " retries INTEGER NOT NULL DEFAULT 0 CHECK(retries >= 0),"
            " best_completion_time REAL NOT NULL DEFAULT 0 CHECK(best_completion_time >= 0),"
            " best_collectibles INTEGER NOT NULL DEFAULT 0 CHECK(best_collectibles >= 0),"
            " best_score INTEGER NOT NULL DEFAULT 0 CHECK(best_score >= 0),"
            " assistance_used INTEGER NOT NULL DEFAULT 0 CHECK(assistance_used IN (0,1)),"
            " completed_at TEXT,"
            " PRIMARY KEY(game_id,mission_id)"
            ");"
            "CREATE TABLE player_achievements("
            " game_id TEXT NOT NULL REFERENCES player_profiles(game_id) ON DELETE CASCADE,"
            " achievement_id TEXT NOT NULL,"
            " mission_id TEXT NOT NULL,"
            " achievement_value TEXT NOT NULL,"
            " earned_at TEXT NOT NULL,"
            " PRIMARY KEY(game_id,achievement_id)"
            ");"
            "CREATE TABLE mission_completion_events("
            " game_id TEXT NOT NULL REFERENCES player_profiles(game_id) ON DELETE CASCADE,"
            " run_id TEXT NOT NULL,"
            " mission_id TEXT NOT NULL,"
            " distance REAL NOT NULL CHECK(distance >= 0),"
            " stars INTEGER NOT NULL CHECK(stars BETWEEN 1 AND 3),"
            " completion_time REAL NOT NULL CHECK(completion_time >= 0),"
            " collectibles INTEGER NOT NULL CHECK(collectibles >= 0),"
            " score INTEGER NOT NULL CHECK(score >= 0),"
            " assistance_used INTEGER NOT NULL CHECK(assistance_used IN (0,1)),"
            " completed_at TEXT NOT NULL,"
            " PRIMARY KEY(game_id,run_id)"
            ");"
            "CREATE INDEX mission_progress_status_idx ON mission_progress(game_id,status);"
            "CREATE INDEX player_achievements_mission_idx ON player_achievements(game_id,mission_id);"
            "PRAGMA user_version=2;";
        if (!Execute(schemaSql, error) || !validateKnownSchema(db_, 2, error) || !transaction.Commit()) {
            initializationStage_ = "initialize_schema_2_failed";
            return fail();
        }
        schemaVersion = 2;
        schemaVersion_ = 2;
        mutationCommitted_ = true;
        newlyInitialized = true;
    } else if (schemaVersion == 1 || schemaVersion == 2) {
        initializationStage_ = "validate_source_schema";
        bool alreadyHasSchemaThree = false;
        if (!validateKnownSchema(db_, schemaVersion, error)) {
            if (schemaVersion == 2) {
                std::string schemaThreeError;
                if (validateKnownSchema(db_, 3, schemaThreeError)) {
                    alreadyHasSchemaThree = true;
                    error.clear();
                } else {
                    error = schemaThreeError;
                    compatibilityDecision_ = "unrecognized_schema_layout";
                    return fail();
                }
            } else {
                compatibilityDecision_ = "unrecognized_schema_layout";
                return fail();
            }
        }
        initializationStage_ = "backup_before_migration";
        backupResult_ = "in_progress";
        if (!createVerifiedMigrationBackup(db_, path, schemaVersion, lastBackupPath_, error)) {
            backupResult_ = "failed";
            compatibilityDecision_ = "migration_blocked_backup_failed";
            return fail();
        }
        backupResult_ = "verified";
        compatibilityDecision_ = schemaVersion == 1 ? "upgrade_schema_1_to_4" :
            (alreadyHasSchemaThree ? "repair_schema_3_metadata" : "upgrade_schema_2_to_4");
    } else if (schemaVersion == 3) {
        initializationStage_ = "validate_schema_3_compatibility";
        if (!validateKnownSchema(db_, 3, error)) {
            compatibilityDecision_ = "schema_3_layout_not_compatible";
            return fail();
        }
        initializationStage_ = "backup_before_migration";
        backupResult_ = "in_progress";
        if (!createVerifiedMigrationBackup(db_, path, schemaVersion, lastBackupPath_, error)) {
            backupResult_ = "failed";
            compatibilityDecision_ = "migration_blocked_backup_failed";
            return fail();
        }
        backupResult_ = "verified";
        compatibilityDecision_ = "upgrade_schema_3_to_4";
    } else if (schemaVersion == 4) {
        initializationStage_ = "validate_schema_4_compatibility";
        if (!validateKnownSchema(db_, 4, error)) {
            compatibilityDecision_ = "schema_4_layout_not_compatible";
            return fail();
        }
        compatibilityDecision_ = "recognized_additive_schema_4";
    }

    if (schemaVersion == 1) {
        initializationStage_ = "migration_1_to_2";
        Transaction transaction(db_, error);
        if (!transaction.active()) {
            return fail();
        }
        const char* migrationSql =
            "ALTER TABLE mission_progress ADD COLUMN attempts INTEGER NOT NULL DEFAULT 0 CHECK(attempts >= 0);"
            "ALTER TABLE mission_progress ADD COLUMN failures INTEGER NOT NULL DEFAULT 0 CHECK(failures >= 0);"
            "ALTER TABLE mission_progress ADD COLUMN checkpoints INTEGER NOT NULL DEFAULT 0 CHECK(checkpoints >= 0);"
            "ALTER TABLE mission_progress ADD COLUMN retries INTEGER NOT NULL DEFAULT 0 CHECK(retries >= 0);"
            "ALTER TABLE mission_progress ADD COLUMN best_completion_time REAL NOT NULL DEFAULT 0 CHECK(best_completion_time >= 0);"
            "ALTER TABLE mission_progress ADD COLUMN best_collectibles INTEGER NOT NULL DEFAULT 0 CHECK(best_collectibles >= 0);"
            "ALTER TABLE mission_progress ADD COLUMN best_score INTEGER NOT NULL DEFAULT 0 CHECK(best_score >= 0);"
            "ALTER TABLE mission_progress ADD COLUMN assistance_used INTEGER NOT NULL DEFAULT 0 CHECK(assistance_used IN (0,1));"
            "ALTER TABLE mission_completion_events ADD COLUMN completion_time REAL NOT NULL DEFAULT 0 CHECK(completion_time >= 0);"
            "ALTER TABLE mission_completion_events ADD COLUMN collectibles INTEGER NOT NULL DEFAULT 0 CHECK(collectibles >= 0);"
            "ALTER TABLE mission_completion_events ADD COLUMN score INTEGER NOT NULL DEFAULT 0 CHECK(score >= 0);"
            "ALTER TABLE mission_completion_events ADD COLUMN assistance_used INTEGER NOT NULL DEFAULT 0 CHECK(assistance_used IN (0,1));"
            "PRAGMA user_version=2;";
        if (!Execute(migrationSql, error) || !validateKnownSchema(db_, 2, error) || !transaction.Commit()) {
            initializationStage_ = "migration_1_to_2_failed";
            return fail();
        }
        schemaVersion = 2;
        schemaVersion_ = 2;
        mutationCommitted_ = true;
    }

    if (schemaVersion == 2) {
        initializationStage_ = "migration_2_to_3";
        Transaction transaction(db_, error);
        if (!transaction.active()) return fail();
        const char* migrationSql =
            "CREATE TABLE IF NOT EXISTS player_skill_memory("
            " game_id TEXT NOT NULL REFERENCES player_profiles(game_id) ON DELETE CASCADE,"
            " skill_id TEXT NOT NULL,"
            " introduced INTEGER NOT NULL DEFAULT 0 CHECK(introduced IN (0,1)),"
            " practice_opportunities INTEGER NOT NULL DEFAULT 0 CHECK(practice_opportunities BETWEEN 0 AND 1000000),"
            " practice_successes INTEGER NOT NULL DEFAULT 0 CHECK(practice_successes BETWEEN 0 AND practice_opportunities),"
            " hints_requested INTEGER NOT NULL DEFAULT 0 CHECK(hints_requested BETWEEN 0 AND 1000000),"
            " transfer_opportunities INTEGER NOT NULL DEFAULT 0 CHECK(transfer_opportunities BETWEEN 0 AND 1000000),"
            " transfer_successes INTEGER NOT NULL DEFAULT 0 CHECK(transfer_successes BETWEEN 0 AND transfer_opportunities),"
            " introduction_mission_id TEXT NOT NULL DEFAULT '',"
            " practice_mission_id TEXT NOT NULL DEFAULT '',"
            " transfer_mission_id TEXT NOT NULL DEFAULT '',"
            " updated_at TEXT NOT NULL,"
            " PRIMARY KEY(game_id,skill_id)"
            ");"
            "PRAGMA user_version=3;";
        if (!Execute(migrationSql, error) || !validateKnownSchema(db_, 3, error) || !transaction.Commit()) {
            initializationStage_ = "migration_2_to_3_failed";
            return fail();
        }
        schemaVersion = 3;
        schemaVersion_ = 3;
        mutationCommitted_ = true;
    }

    if (schemaVersion == 3) {
        initializationStage_ = "migration_3_to_4";
        Transaction transaction(db_, error);
        if (!transaction.active()) return fail();
        const char* migrationSql =
            "ALTER TABLE player_profile_state ADD COLUMN naya_hair_color INTEGER NOT NULL DEFAULT -1 "
                "CHECK(naya_hair_color BETWEEN -1 AND 5);"
            "ALTER TABLE player_profile_state ADD COLUMN naya_outfit_color INTEGER NOT NULL DEFAULT -1 "
                "CHECK(naya_outfit_color BETWEEN -1 AND 5);"
            "ALTER TABLE player_profile_state ADD COLUMN sol_hair_color INTEGER NOT NULL DEFAULT -1 "
                "CHECK(sol_hair_color BETWEEN -1 AND 5);"
            "ALTER TABLE player_profile_state ADD COLUMN sol_outfit_color INTEGER NOT NULL DEFAULT -1 "
                "CHECK(sol_outfit_color BETWEEN -1 AND 5);"
            "PRAGMA user_version=4;";
        if (!Execute(migrationSql, error) || !validateKnownSchema(db_, 4, error) || !transaction.Commit()) {
            initializationStage_ = "migration_3_to_4_failed";
            return fail();
        }
        schemaVersion = 4;
        schemaVersion_ = 4;
        mutationCommitted_ = true;
    }

    initializationStage_ = "validate_final_schema";
    if (!validateKnownSchema(db_, kProfileSchemaVersion, error)) {
        compatibilityDecision_ = "final_schema_validation_failed";
        return fail();
    }
    {
        Statement integrity(db_, "PRAGMA quick_check", error);
        if (!integrity.valid() || sqlite3_step(integrity.get()) != SQLITE_ROW ||
            columnText(integrity.get(), 0) != "ok") {
            error = "The profile database failed its post-initialization integrity check.";
            initializationStage_ = "final_integrity_check_failed";
            lastSqliteErrorCode_ = SQLITE_CORRUPT;
            return fail();
        }
    }
    {
        Statement foreignKeys(db_, "PRAGMA foreign_key_check", error);
        if (!foreignKeys.valid()) return fail();
        const int result = sqlite3_step(foreignKeys.get());
        if (result != SQLITE_DONE) {
            error = "The profile database contains inconsistent profile references.";
            initializationStage_ = "foreign_key_check_failed";
            lastSqliteErrorCode_ = SQLITE_CONSTRAINT_FOREIGNKEY;
            return fail();
        }
    }

    initializationStage_ = "configure_durability";
    if (!Execute("PRAGMA journal_mode=WAL", error) || !Execute("PRAGMA synchronous=FULL", error)) {
        return fail();
    }
    schemaVersion_ = kProfileSchemaVersion;
    if (newlyInitialized) compatibilityDecision_ = "first_launch_schema_4_ready";
    initializationStage_ = "ready";
    return true;
}

const std::wstring& PlayerDatabase::DatabasePath() const {
    return databasePath_;
}

const std::wstring& PlayerDatabase::LastBackupPath() const {
    return lastBackupPath_;
}

int PlayerDatabase::DetectedSchemaVersion() const {
    return detectedSchemaVersion_;
}

int PlayerDatabase::SchemaVersion() const {
    return schemaVersion_;
}

int PlayerDatabase::LastSqliteErrorCode() const {
    return lastSqliteErrorCode_;
}

const std::string& PlayerDatabase::InitializationStage() const {
    return initializationStage_;
}

const std::string& PlayerDatabase::CompatibilityDecision() const {
    return compatibilityDecision_;
}

const std::string& PlayerDatabase::BackupResult() const {
    return backupResult_;
}

bool PlayerDatabase::RecoveryAttempted() const {
    return recoveryAttempted_;
}

bool PlayerDatabase::MutationCommitted() const {
    return mutationCommitted_;
}

bool PlayerDatabase::IsOpen() const {
    return db_ != nullptr;
}

void PlayerDatabase::Close() {
    if (db_) sqlite3_close_v2(db_);
    db_ = nullptr;
}

bool PlayerDatabase::Execute(const char* sql, std::string& error) {
    if (!db_) {
        error = "The player database is not open.";
        return false;
    }
    return executeSql(db_, sql, error);
}

bool PlayerDatabase::FindProfiles(const std::string& normalizedName,
                                  std::vector<PlayerProfileSummary>& profiles,
                                  std::string& error) {
    profiles.clear();
    if (!db_) { error = "The player database is not open."; return false; }
    std::string checkedName;
    if (!NormalizeAndValidateName(normalizedName, checkedName, error)) return false;
    Statement statement(db_,
        "SELECT game_id,player_name,age,created_at,last_played_at "
        "FROM player_profiles WHERE player_name=?1 COLLATE NOCASE "
        "ORDER BY last_played_at DESC,game_id ASC", error);
    if (!statement.valid() || !bindText(db_, statement.get(), 1, checkedName, error)) return false;
    int result = SQLITE_OK;
    while ((result = sqlite3_step(statement.get())) == SQLITE_ROW) {
        PlayerProfileSummary profile;
        profile.gameId = columnText(statement.get(), 0);
        profile.playerName = columnText(statement.get(), 1);
        profile.age = sqlite3_column_int(statement.get(), 2);
        profile.createdAt = columnText(statement.get(), 3);
        profile.lastPlayedAt = columnText(statement.get(), 4);
        profiles.push_back(profile);
    }
    if (result != SQLITE_DONE) {
        error = sqliteError(db_, "Could not search saved profiles");
        return false;
    }
    return true;
}

bool PlayerDatabase::CreateProfile(const std::string& normalizedName, int age,
                                   const std::vector<MissionDefinition>& missions,
                                   const PlayerProgressState& legacyProgress,
                                   PlayerProfileSummary& profile,
                                   PlayerProgressState& initialProgress,
                                   bool& importedLegacyProgress,
                                   std::string& error) {
    if (!db_) { error = "The player database is not open."; return false; }
    std::string checkedName;
    if (!NormalizeAndValidateName(normalizedName, checkedName, error) || !ValidateAge(age, error)) return false;
    if (missions.empty()) { error = "No campaign missions are registered in this build."; return false; }

    Transaction transaction(db_, error);
    if (!transaction.active()) return false;
    int existingProfiles = 0;
    if (!readScalarInt(db_, "SELECT COUNT(*) FROM player_profiles", existingProfiles, error)) return false;
    importedLegacyProgress = existingProfiles == 0;
    initialProgress = importedLegacyProgress ? legacyProgress : PlayerProgressState{};
    if (initialProgress.tokens < 0 || initialProgress.tokens > 1000000000) initialProgress.tokens = 0;

    Statement idQuery(db_, "SELECT lower(hex(randomblob(16)))", error);
    if (!idQuery.valid() || sqlite3_step(idQuery.get()) != SQLITE_ROW) {
        error = sqliteError(db_, "Could not create a unique Game ID");
        return false;
    }
    profile.gameId = columnText(idQuery.get(), 0);
    profile.playerName = checkedName;
    profile.age = age;

    Statement insertProfile(db_,
        "INSERT INTO player_profiles(game_id,player_name,age,created_at,last_played_at) "
        "VALUES(?1,?2,?3,strftime('%Y-%m-%dT%H:%M:%fZ','now'),strftime('%Y-%m-%dT%H:%M:%fZ','now'))", error);
    if (!insertProfile.valid() || !bindText(db_, insertProfile.get(), 1, profile.gameId, error) ||
        !bindText(db_, insertProfile.get(), 2, profile.playerName, error) ||
        !bindInt(db_, insertProfile.get(), 3, age, error) || !stepDone(db_, insertProfile.get(), error)) return false;

    Statement insertState(db_, "INSERT INTO player_profile_state(game_id,token_balance) VALUES(?1,?2)", error);
    if (!insertState.valid() || !bindText(db_, insertState.get(), 1, profile.gameId, error) ||
        !bindInt(db_, insertState.get(), 2, initialProgress.tokens, error) ||
        !stepDone(db_, insertState.get(), error)) return false;
    if (!WriteProfileState(profile.gameId, missions, initialProgress, true, error)) return false;

    if (importedLegacyProgress) {
        for (const MissionDefinition& mission : missions) {
            const int season = mission.season;
            const int level = mission.level;
            if (season < 0 || season >= 3 || level < 0 || level >= 10) continue;
            if (initialProgress.levelCompleted[season][level]) {
                if (!InsertAchievement(profile.gameId, "mission." + mission.missionId + ".complete",
                                       mission.missionId, "legacy_progress_migrated", error)) return false;
                if (initialProgress.taskCompleted[season][level] &&
                    !InsertAchievement(profile.gameId, "mission." + mission.missionId + ".bonus",
                                       mission.missionId, "legacy_bonus_migrated", error)) return false;
            }
        }
    }
    if (!transaction.Commit()) return false;
    return ReadProfile(profile.gameId, profile, error);
}

bool PlayerDatabase::ResumeProfile(const std::string& gameId, int enteredAge,
                                   const std::vector<MissionDefinition>& missions,
                                   PlayerProfileSummary& profile,
                                   PlayerProgressState& progress,
                                   std::vector<PlayerAchievementRecord>& achievements,
                                   std::string& error) {
    if (!db_) { error = "The player database is not open."; return false; }
    if (gameId.empty()) { error = "Select a saved profile before resuming."; return false; }
    if (!ValidateAge(enteredAge, error)) return false;
    Transaction transaction(db_, error);
    if (!transaction.active()) return false;

    Statement update(db_,
        "UPDATE player_profiles SET age=?1,last_played_at=strftime('%Y-%m-%dT%H:%M:%fZ','now') "
        "WHERE game_id=?2", error);
    if (!update.valid() || !bindInt(db_, update.get(), 1, enteredAge, error) ||
        !bindText(db_, update.get(), 2, gameId, error) || !stepDone(db_, update.get(), error)) return false;
    if (sqlite3_changes(db_) != 1) { error = "That saved profile no longer exists."; return false; }
    if (!ReadProfile(gameId, profile, error) ||
        !ReadProgress(gameId, missions, progress, error) ||
        !ReadAchievements(gameId, achievements, error)) return false;
    // Availability is independent from completion. Reconcile older locked
    // mission rows while preserving every completed record and metric column.
    if (!WriteProfileState(gameId, missions, progress, false, error)) return false;
    if (!transaction.Commit()) return false;
    profile.age = enteredAge;
    return true;
}

bool PlayerDatabase::ListAchievements(const std::string& gameId,
                                     std::vector<PlayerAchievementRecord>& achievements,
                                     std::string& error) {
    if (!db_) { error = "The player database is not open."; return false; }
    return ReadAchievements(gameId, achievements, error);
}

bool PlayerDatabase::SaveProgression(const std::string& gameId,
                                    const std::vector<MissionDefinition>& missions,
                                    const PlayerProgressState& progress,
                                    std::string& error) {
    if (!db_) { error = "The player database is not open."; return false; }
    if (gameId.empty()) { error = "No active Game ID is selected."; return false; }
    Transaction transaction(db_, error);
    if (!transaction.active()) return false;
    if (!WriteProfileState(gameId, missions, progress, false, error)) return false;
    if (!transaction.Commit()) return false;
    return true;
}

bool PlayerDatabase::LoadAppearance(const std::string& gameId,
                                   PlayerAppearanceState& appearance,
                                   std::string& error) {
    appearance = PlayerAppearanceState{};
    if (!db_) { error = "The player database is not open."; return false; }
    if (gameId.empty()) { error = "No active Game ID is selected."; return false; }

    Statement statement(db_,
        "SELECT naya_hair_color,naya_outfit_color,sol_hair_color,sol_outfit_color "
        "FROM player_profile_state WHERE game_id=?1", error);
    if (!statement.valid() || !bindText(db_, statement.get(), 1, gameId, error)) return false;
    const int result = sqlite3_step(statement.get());
    if (result != SQLITE_ROW) {
        error = result == SQLITE_DONE ? "The saved profile has no appearance state." :
            sqliteError(db_, "Could not load saved character appearance");
        return false;
    }

    PlayerAppearanceState loaded;
    loaded.nayaHairColor = sqlite3_column_int(statement.get(), 0);
    loaded.nayaOutfitColor = sqlite3_column_int(statement.get(), 1);
    loaded.solHairColor = sqlite3_column_int(statement.get(), 2);
    loaded.solOutfitColor = sqlite3_column_int(statement.get(), 3);
    if (!validAppearanceColor(loaded.nayaHairColor) ||
        !validAppearanceColor(loaded.nayaOutfitColor) ||
        !validAppearanceColor(loaded.solHairColor) ||
        !validAppearanceColor(loaded.solOutfitColor)) {
        error = "Saved character appearance values are invalid; authored defaults will be used.";
        return false;
    }
    appearance = loaded;
    return true;
}

bool PlayerDatabase::SaveAppearance(const std::string& gameId,
                                   const PlayerAppearanceState& appearance,
                                   std::string& error) {
    if (!db_) { error = "The player database is not open."; return false; }
    if (gameId.empty()) { error = "No active Game ID is selected."; return false; }
    if (!validAppearanceColor(appearance.nayaHairColor) ||
        !validAppearanceColor(appearance.nayaOutfitColor) ||
        !validAppearanceColor(appearance.solHairColor) ||
        !validAppearanceColor(appearance.solOutfitColor)) {
        error = "Character appearance contains a color outside the supported palette.";
        return false;
    }

    Transaction transaction(db_, error);
    if (!transaction.active()) return false;
    Statement update(db_,
        "UPDATE player_profile_state SET naya_hair_color=?1,naya_outfit_color=?2,"
        "sol_hair_color=?3,sol_outfit_color=?4 WHERE game_id=?5", error);
    if (!update.valid() ||
        !bindInt(db_, update.get(), 1, appearance.nayaHairColor, error) ||
        !bindInt(db_, update.get(), 2, appearance.nayaOutfitColor, error) ||
        !bindInt(db_, update.get(), 3, appearance.solHairColor, error) ||
        !bindInt(db_, update.get(), 4, appearance.solOutfitColor, error) ||
        !bindText(db_, update.get(), 5, gameId, error) ||
        !stepDone(db_, update.get(), error)) return false;
    if (sqlite3_changes(db_) != 1) {
        error = "The saved profile was not found while saving character appearance.";
        return false;
    }
    return transaction.Commit();
}

bool PlayerDatabase::BeginMission(const std::string& gameId, const std::string& missionId,
                                  const std::string& runId,
                                  const std::vector<MissionDefinition>& missions,
                                  PlayerProgressState& progress,
                                  std::string& error) {
    if (!db_) { error = "The player database is not open."; return false; }
    if (gameId.empty() || runId.empty()) { error = "Mission start is missing its Game ID or run ID."; return false; }
    size_t missionIndex = 0;
    if (!findMission(missions, missionId, missionIndex)) {
        error = "The selected mission has no registered stable ID.";
        return false;
    }
    const MissionDefinition& definition = missions[missionIndex];
    if (definition.season < 0 || definition.season >= 3 || definition.level < 0 || definition.level >= 10) {
        error = "The selected mission has invalid campaign coordinates.";
        return false;
    }
    Transaction transaction(db_, error);
    if (!transaction.active()) return false;

    Statement update(db_,
        "UPDATE mission_progress SET "
        "attempts=attempts+1, "
        "failures=failures+CASE WHEN status='in_progress' THEN 1 ELSE 0 END, "
        "retries=retries+CASE WHEN status IN ('in_progress','completed') THEN 1 ELSE 0 END, "
        "status=CASE WHEN status='completed' THEN 'completed' ELSE 'in_progress' END "
        "WHERE game_id=?1 AND mission_id=?2 AND status IN ('unlocked','in_progress','completed')", error);
    if (!update.valid() || !bindText(db_, update.get(), 1, gameId, error) ||
        !bindText(db_, update.get(), 2, missionId, error) || !stepDone(db_, update.get(), error)) return false;
    if (sqlite3_changes(db_) != 1) {
        error = "This mission is still locked in the selected profile.";
        return false;
    }

    for (int season = 0; season < 3; ++season)
        for (int level = 0; level < 10; ++level) progress.inProgress[season][level] = 0;
    progress.inProgress[definition.season][definition.level] = 1;
    if (!WriteProfileState(gameId, missions, progress, false, error)) return false;
    Statement touch(db_, "UPDATE player_profiles SET last_played_at=strftime('%Y-%m-%dT%H:%M:%fZ','now') WHERE game_id=?1", error);
    if (!touch.valid() || !bindText(db_, touch.get(), 1, gameId, error) || !stepDone(db_, touch.get(), error)) return false;
    if (sqlite3_changes(db_) != 1) { error = "The selected profile could not be updated."; return false; }
    if (!transaction.Commit()) return false;
    return true;
}

bool PlayerDatabase::RecordMissionCheckpoint(const std::string& gameId,
                                             const std::string& missionId,
                                             std::string& error) {
    if (!db_) { error = "The player database is not open."; return false; }
    Statement update(db_,
        "UPDATE mission_progress SET checkpoints=checkpoints+1 "
        "WHERE game_id=?1 AND mission_id=?2 AND status IN ('in_progress','completed')", error);
    if (!update.valid() || !bindText(db_, update.get(), 1, gameId, error) ||
        !bindText(db_, update.get(), 2, missionId, error) || !stepDone(db_, update.get(), error)) return false;
    if (sqlite3_changes(db_) != 1) { error = "No active mission run was found for this checkpoint."; return false; }
    return true;
}

bool PlayerDatabase::RecordMissionFailure(const std::string& gameId,
                                          const std::string& missionId,
                                          std::string& error) {
    if (!db_) { error = "The player database is not open."; return false; }
    Statement update(db_,
        "UPDATE mission_progress SET failures=failures+1 "
        "WHERE game_id=?1 AND mission_id=?2 AND status IN ('in_progress','completed')", error);
    if (!update.valid() || !bindText(db_, update.get(), 1, gameId, error) ||
        !bindText(db_, update.get(), 2, missionId, error) || !stepDone(db_, update.get(), error)) return false;
    if (sqlite3_changes(db_) != 1) { error = "No active mission run was found for this recovery."; return false; }
    return true;
}

bool PlayerDatabase::CreateRunId(std::string& runId, std::string& error) {
    if (!db_) { error = "The player database is not open."; return false; }
    Statement statement(db_, "SELECT lower(hex(randomblob(16)))", error);
    if (!statement.valid() || sqlite3_step(statement.get()) != SQLITE_ROW) {
        error = sqliteError(db_, "Could not create a mission run ID");
        return false;
    }
    runId = columnText(statement.get(), 0);
    return !runId.empty();
}

bool PlayerDatabase::CompleteMission(const std::string& gameId, const std::string& runId,
                                     const std::string& missionId, const std::string& nextMissionId,
                                     double bestDistance, int bestStars, bool bonusEarned,
                                     double completionTime, int collectibles, int score,
                                     bool difficultyAssistanceUsed,
                                     const std::vector<MissionDefinition>& missions,
                                     const PlayerProgressState& resultingProgress,
                                     std::string& error) {
    if (!db_) { error = "The player database is not open."; return false; }
    if (gameId.empty() || runId.empty() || missionId.empty()) {
        error = "Mission completion is missing its Game ID, run ID, or stable mission ID.";
        return false;
    }
    if (!std::isfinite(bestDistance) || bestDistance < 0.0 ||
        !std::isfinite(completionTime) || completionTime < 0.0 ||
        collectibles < 0 || score < 0 || bestStars < 1 || bestStars > 3) {
        error = "Mission completion data failed validation.";
        return false;
    }
    size_t missionIndex = 0;
    if (!findMission(missions, missionId, missionIndex)) {
        error = "The completed mission is not registered in the campaign.";
        return false;
    }
    if (!nextMissionId.empty()) {
        size_t nextIndex = 0;
        if (!findMission(missions, nextMissionId, nextIndex)) {
            error = "The next campaign mission ID is not present in this build.";
            return false;
        }
    }
    const MissionDefinition& definition = missions[missionIndex];
    if (definition.nextMissionId != nextMissionId) {
        error = "The requested unlock does not match the registered campaign chain.";
        return false;
    }
    if (definition.season < 0 || definition.season >= 3 || definition.level < 0 || definition.level >= 10 ||
        !resultingProgress.levelCompleted[definition.season][definition.level]) {
        error = "Mission completion did not include the completed profile state.";
        return false;
    }

    Transaction transaction(db_, error);
    if (!transaction.active()) return false;
    if (!WriteProfileState(gameId, missions, resultingProgress, false, error)) return false;

    Statement event(db_,
        "INSERT OR IGNORE INTO mission_completion_events("
        "game_id,run_id,mission_id,distance,stars,completion_time,collectibles,score,assistance_used,completed_at) "
        "VALUES(?1,?2,?3,?4,?5,?6,?7,?8,?9,strftime('%Y-%m-%dT%H:%M:%fZ','now'))", error);
    if (!event.valid() || !bindText(db_, event.get(), 1, gameId, error) ||
        !bindText(db_, event.get(), 2, runId, error) ||
        !bindText(db_, event.get(), 3, missionId, error) ||
        !bindDouble(db_, event.get(), 4, bestDistance, error) ||
        !bindInt(db_, event.get(), 5, bestStars, error) ||
        !bindDouble(db_, event.get(), 6, completionTime, error) ||
        !bindInt(db_, event.get(), 7, collectibles, error) ||
        !bindInt(db_, event.get(), 8, score, error) ||
        !bindInt(db_, event.get(), 9, difficultyAssistanceUsed ? 1 : 0, error) ||
        !stepDone(db_, event.get(), error)) return false;
    const int completionIncrement = sqlite3_changes(db_) == 1 ? 1 : 0;

    Statement progress(db_,
        "INSERT INTO mission_progress(game_id,mission_id,status,best_distance,completion_count,best_stars,"
        "best_completion_time,best_collectibles,best_score,assistance_used,completed_at) "
        "VALUES(?1,?2,'completed',?3,?4,?5,?6,?7,?8,?9,strftime('%Y-%m-%dT%H:%M:%fZ','now')) "
        "ON CONFLICT(game_id,mission_id) DO UPDATE SET status='completed', "
        "best_distance=MAX(mission_progress.best_distance,excluded.best_distance), "
        "completion_count=mission_progress.completion_count+excluded.completion_count, "
        "best_stars=MAX(mission_progress.best_stars,excluded.best_stars), "
        "best_completion_time=CASE WHEN mission_progress.best_completion_time<=0 OR "
        "mission_progress.best_completion_time>excluded.best_completion_time "
        "THEN excluded.best_completion_time ELSE mission_progress.best_completion_time END, "
        "best_collectibles=MAX(mission_progress.best_collectibles,excluded.best_collectibles), "
        "best_score=MAX(mission_progress.best_score,excluded.best_score), "
        "assistance_used=MAX(mission_progress.assistance_used,excluded.assistance_used), "
        "completed_at=excluded.completed_at", error);
    if (!progress.valid() || !bindText(db_, progress.get(), 1, gameId, error) ||
        !bindText(db_, progress.get(), 2, missionId, error) ||
        !bindDouble(db_, progress.get(), 3, bestDistance, error) ||
        !bindInt(db_, progress.get(), 4, completionIncrement, error) ||
        !bindInt(db_, progress.get(), 5, bestStars, error) ||
        !bindDouble(db_, progress.get(), 6, completionTime, error) ||
        !bindInt(db_, progress.get(), 7, collectibles, error) ||
        !bindInt(db_, progress.get(), 8, score, error) ||
        !bindInt(db_, progress.get(), 9, difficultyAssistanceUsed ? 1 : 0, error) ||
        !stepDone(db_, progress.get(), error)) return false;

    if (!InsertAchievement(gameId, "mission." + missionId + ".complete", missionId, "completed", error)) return false;
    if (bonusEarned && !InsertAchievement(gameId, "mission." + missionId + ".bonus", missionId, "bonus_cleared", error)) return false;

    if (!nextMissionId.empty()) {
        Statement unlock(db_,
            "UPDATE mission_progress SET status=CASE WHEN status='completed' THEN 'completed' ELSE 'unlocked' END "
            "WHERE game_id=?1 AND mission_id=?2", error);
        if (!unlock.valid() || !bindText(db_, unlock.get(), 1, gameId, error) ||
            !bindText(db_, unlock.get(), 2, nextMissionId, error) || !stepDone(db_, unlock.get(), error)) return false;
        if (sqlite3_changes(db_) != 1) {
            error = "The next mission could not be unlocked; completion was rolled back.";
            return false;
        }
    }

    Statement touch(db_, "UPDATE player_profiles SET last_played_at=strftime('%Y-%m-%dT%H:%M:%fZ','now') WHERE game_id=?1", error);
    if (!touch.valid() || !bindText(db_, touch.get(), 1, gameId, error) || !stepDone(db_, touch.get(), error)) return false;
    if (sqlite3_changes(db_) != 1) { error = "The active profile no longer exists; completion was rolled back."; return false; }
    if (!transaction.Commit()) return false;
    return true;
}

bool PlayerDatabase::ReadMissionRecord(const std::string& gameId, const std::string& missionId,
                                      MissionRecordSummary& record, std::string& error) {
    record = MissionRecordSummary{};
    if (!db_) { error = "The player database is not open."; return false; }
    if (gameId.empty() || missionId.empty()) {
        error = "A Game ID and mission ID are required to read a mission record.";
        return false;
    }

    Statement statement(db_,
        "SELECT completion_count,best_distance,best_stars,best_completion_time,"
        "best_collectibles,best_score FROM mission_progress WHERE game_id=?1 AND mission_id=?2", error);
    if (!statement.valid() || !bindText(db_, statement.get(), 1, gameId, error) ||
        !bindText(db_, statement.get(), 2, missionId, error)) return false;
    const int result = sqlite3_step(statement.get());
    if (result == SQLITE_DONE) {
        error.clear();
        return true;
    }
    if (result != SQLITE_ROW) {
        error = sqliteError(db_, "Could not read the mission personal record");
        return false;
    }

    record.found = true;
    record.completionCount = sqlite3_column_int(statement.get(), 0);
    record.bestDistance = sqlite3_column_double(statement.get(), 1);
    record.bestStars = sqlite3_column_int(statement.get(), 2);
    record.bestCompletionTime = sqlite3_column_double(statement.get(), 3);
    record.bestCollectibles = sqlite3_column_int(statement.get(), 4);
    record.bestScore = sqlite3_column_int(statement.get(), 5);
    if (record.completionCount < 0 || record.bestDistance < 0.0 ||
        record.bestStars < 0 || record.bestStars > 3 ||
        record.bestCompletionTime < 0.0 || record.bestCollectibles < 0 || record.bestScore < 0) {
        record = MissionRecordSummary{};
        error = "The mission personal record contains invalid values.";
        return false;
    }
    error.clear();
    return true;
}

bool PlayerDatabase::ReadMissionRun(const std::string& gameId, const std::string& runId,
                                    const std::string& missionId, MissionRunRecord& record,
                                    std::string& error) {
    record = MissionRunRecord{};
    if (!db_) { error = "The player database is not open."; return false; }
    if (gameId.empty() || runId.empty() || missionId.empty()) {
        error = "A Game ID, run ID, and mission ID are required to verify a mission result.";
        return false;
    }

    Statement statement(db_,
        "SELECT e.distance,e.stars,e.completion_time,e.collectibles,e.score,e.assistance_used,"
        "e.completed_at,p.completion_count,p.best_distance,p.best_stars,p.best_completion_time,"
        "p.best_collectibles,p.best_score FROM mission_completion_events e "
        "LEFT JOIN mission_progress p ON p.game_id=e.game_id AND p.mission_id=e.mission_id "
        "WHERE e.game_id=?1 AND e.run_id=?2 AND e.mission_id=?3", error);
    if (!statement.valid() || !bindText(db_, statement.get(), 1, gameId, error) ||
        !bindText(db_, statement.get(), 2, runId, error) ||
        !bindText(db_, statement.get(), 3, missionId, error)) return false;
    const int result = sqlite3_step(statement.get());
    if (result == SQLITE_DONE) {
        error.clear();
        return true;
    }
    if (result != SQLITE_ROW) {
        error = sqliteError(db_, "Could not verify the saved mission result");
        return false;
    }

    record.found = true;
    record.distance = sqlite3_column_double(statement.get(), 0);
    record.stars = sqlite3_column_int(statement.get(), 1);
    record.completionTime = sqlite3_column_double(statement.get(), 2);
    record.collectibles = sqlite3_column_int(statement.get(), 3);
    record.score = sqlite3_column_int(statement.get(), 4);
    record.assistanceUsed = sqlite3_column_int(statement.get(), 5) != 0;
    record.completedAt = columnText(statement.get(), 6);
    record.personalBest.found = true;
    record.personalBest.completionCount = sqlite3_column_int(statement.get(), 7);
    record.personalBest.bestDistance = sqlite3_column_double(statement.get(), 8);
    record.personalBest.bestStars = sqlite3_column_int(statement.get(), 9);
    record.personalBest.bestCompletionTime = sqlite3_column_double(statement.get(), 10);
    record.personalBest.bestCollectibles = sqlite3_column_int(statement.get(), 11);
    record.personalBest.bestScore = sqlite3_column_int(statement.get(), 12);
    if (record.distance < 0.0 || record.stars < 1 || record.stars > 3 ||
        record.completionTime < 0.0 || record.collectibles < 0 || record.score < 0 ||
        record.personalBest.completionCount < 1 || record.personalBest.bestDistance < 0.0 ||
        record.personalBest.bestStars < 1 || record.personalBest.bestStars > 3 ||
        record.personalBest.bestCompletionTime < 0.0 || record.personalBest.bestCollectibles < 0 ||
        record.personalBest.bestScore < 0 || record.completedAt.empty()) {
        record = MissionRunRecord{};
        error = "The saved mission result contains invalid or incomplete values.";
        return false;
    }
    error.clear();
    return true;
}

bool PlayerDatabase::ReadProfile(const std::string& gameId, PlayerProfileSummary& profile,
                                 std::string& error) {
    Statement statement(db_,
        "SELECT game_id,player_name,age,created_at,last_played_at FROM player_profiles WHERE game_id=?1", error);
    if (!statement.valid() || !bindText(db_, statement.get(), 1, gameId, error)) return false;
    const int result = sqlite3_step(statement.get());
    if (result != SQLITE_ROW) {
        error = "The selected Game ID does not exist in the local database.";
        return false;
    }
    profile.gameId = columnText(statement.get(), 0);
    profile.playerName = columnText(statement.get(), 1);
    profile.age = sqlite3_column_int(statement.get(), 2);
    profile.createdAt = columnText(statement.get(), 3);
    profile.lastPlayedAt = columnText(statement.get(), 4);
    return true;
}

bool PlayerDatabase::ReadProgress(const std::string& gameId,
                                  const std::vector<MissionDefinition>& missions,
                                  PlayerProgressState& progress,
                                  std::string& error) {
    progress = PlayerProgressState{};
    Statement state(db_, "SELECT token_balance FROM player_profile_state WHERE game_id=?1", error);
    if (!state.valid() || !bindText(db_, state.get(), 1, gameId, error)) return false;
    if (sqlite3_step(state.get()) != SQLITE_ROW) {
        error = "The selected profile has no progression state. Its records were left untouched.";
        return false;
    }
    progress.tokens = sqlite3_column_int(state.get(), 0);
    if (progress.tokens < 0 || progress.tokens > 1000000000) {
        error = "The selected profile has an invalid token balance. Its records were left untouched.";
        return false;
    }

    Statement upgrades(db_,
        "SELECT runner_id,upgrade_id,level FROM player_upgrades WHERE game_id=?1", error);
    if (!upgrades.valid() || !bindText(db_, upgrades.get(), 1, gameId, error)) return false;
    int result = SQLITE_OK;
    while ((result = sqlite3_step(upgrades.get())) == SQLITE_ROW) {
        const std::string runner = columnText(upgrades.get(), 0);
        const std::string upgrade = columnText(upgrades.get(), 1);
        const int level = sqlite3_column_int(upgrades.get(), 2);
        const int runnerIndex = runner == "Naya" ? 0 : (runner == "Sol" ? 1 : -1);
        int upgradeIndex = -1;
        if (upgrade == "speed") upgradeIndex = 0;
        else if (upgrade == "stamina") upgradeIndex = 1;
        else if (upgrade == "focus") upgradeIndex = 2;
        else if (upgrade == "sync") upgradeIndex = 3;
        else if (upgrade == "glow") upgradeIndex = 4;
        if (runnerIndex < 0 || upgradeIndex < 0 || level < 0 || level > 99) {
            error = "The selected profile has invalid upgrade data. Its records were left untouched.";
            return false;
        }
        if (upgradeIndex == 4) progress.glowUpgrades[runnerIndex] = level;
        else progress.upgrades[runnerIndex][upgradeIndex] = level;
    }
    if (result != SQLITE_DONE) { error = sqliteError(db_, "Could not read player upgrades"); return false; }

    std::vector<bool> found(missions.size(), false);
    Statement missionRows(db_,
        "SELECT mission_id,status,best_stars,completion_count FROM mission_progress WHERE game_id=?1", error);
    if (!missionRows.valid() || !bindText(db_, missionRows.get(), 1, gameId, error)) return false;
    while ((result = sqlite3_step(missionRows.get())) == SQLITE_ROW) {
        const std::string id = columnText(missionRows.get(), 0);
        size_t index = 0;
        if (!findMission(missions, id, index)) continue; // Keep forward-compatible mission rows in SQLite.
        const MissionDefinition& mission = missions[index];
        if (mission.season < 0 || mission.season >= 3 || mission.level < 0 || mission.level >= 10) continue;
        const std::string status = columnText(missionRows.get(), 1);
        const int stars = sqlite3_column_int(missionRows.get(), 2);
        const int completions = sqlite3_column_int(missionRows.get(), 3);
        if (stars < 0 || stars > 3 || completions < 0) {
            error = "The selected profile has invalid mission records. Its data was left untouched.";
            return false;
        }
        progress.levelCompleted[mission.season][mission.level] = status == "completed" ? 1 : 0;
        progress.taskCompleted[mission.season][mission.level] = stars >= 2 ? 1 : 0;
        progress.missionRewardsPaid[mission.season][mission.level] = completions > 0 ? 1 : 0;
        progress.inProgress[mission.season][mission.level] = status == "in_progress" ? 1 : 0;
        found[index] = true;
    }
    if (result != SQLITE_DONE) { error = sqliteError(db_, "Could not read mission progress"); return false; }
    for (size_t i = 0; i < found.size(); ++i) {
        if (!found[i]) {
            error = "The selected profile is missing a campaign mission row. Its records were left untouched.";
            return false;
        }
    }
    return true;
}

bool PlayerDatabase::ReadAchievements(const std::string& gameId,
                                      std::vector<PlayerAchievementRecord>& achievements,
                                      std::string& error) {
    achievements.clear();
    Statement statement(db_,
        "SELECT achievement_id,mission_id,achievement_value,earned_at "
        "FROM player_achievements WHERE game_id=?1 ORDER BY earned_at,achievement_id", error);
    if (!statement.valid() || !bindText(db_, statement.get(), 1, gameId, error)) return false;
    int result = SQLITE_OK;
    while ((result = sqlite3_step(statement.get())) == SQLITE_ROW) {
        PlayerAchievementRecord achievement;
        achievement.achievementId = columnText(statement.get(), 0);
        achievement.missionId = columnText(statement.get(), 1);
        achievement.achievementValue = columnText(statement.get(), 2);
        achievement.earnedAt = columnText(statement.get(), 3);
        achievements.push_back(achievement);
    }
    if (result != SQLITE_DONE) { error = sqliteError(db_, "Could not read achievements"); return false; }
    return true;
}

bool PlayerDatabase::WriteProfileState(const std::string& gameId,
                                       const std::vector<MissionDefinition>& missions,
                                       const PlayerProgressState& progress,
                                       bool initializeMissionHistory,
                                       std::string& error) {
    if (progress.tokens < 0 || progress.tokens > 1000000000) {
        error = "The profile token balance is outside the safe save range.";
        return false;
    }
    Statement state(db_,
        "INSERT INTO player_profile_state(game_id,token_balance) VALUES(?1,?2) "
        "ON CONFLICT(game_id) DO UPDATE SET token_balance=excluded.token_balance", error);
    if (!state.valid() || !bindText(db_, state.get(), 1, gameId, error) ||
        !bindInt(db_, state.get(), 2, progress.tokens, error) || !stepDone(db_, state.get(), error)) return false;

    const char* runners[] = { "Naya", "Sol" };
    const char* upgradeIds[] = { "speed", "stamina", "focus", "sync", "glow" };
    Statement upgrade(db_,
        "INSERT INTO player_upgrades(game_id,runner_id,upgrade_id,level) VALUES(?1,?2,?3,?4) "
        "ON CONFLICT(game_id,runner_id,upgrade_id) DO UPDATE SET level=excluded.level", error);
    if (!upgrade.valid()) return false;
    for (int runner = 0; runner < 2; ++runner) {
        for (int stat = 0; stat < 5; ++stat) {
            const int level = stat == 4 ? progress.glowUpgrades[runner] : progress.upgrades[runner][stat];
            if (level < 0 || level > 99) { error = "Player upgrade data is outside the safe save range."; return false; }
            sqlite3_reset(upgrade.get());
            sqlite3_clear_bindings(upgrade.get());
            if (!bindText(db_, upgrade.get(), 1, gameId, error) ||
                !bindText(db_, upgrade.get(), 2, runners[runner], error) ||
                !bindText(db_, upgrade.get(), 3, upgradeIds[stat], error) ||
                !bindInt(db_, upgrade.get(), 4, level, error) || !stepDone(db_, upgrade.get(), error)) return false;
        }
    }

    Statement missionRow(db_,
        "INSERT INTO mission_progress(game_id,mission_id,status,best_distance,completion_count,best_stars,completed_at) "
        "VALUES(?1,?2,?3,0,?4,?5,CASE WHEN ?3='completed' THEN strftime('%Y-%m-%dT%H:%M:%fZ','now') ELSE NULL END) "
        "ON CONFLICT(game_id,mission_id) DO UPDATE SET status="
        "CASE WHEN mission_progress.status='completed' THEN 'completed' ELSE excluded.status END", error);
    if (!missionRow.valid()) return false;
    for (const MissionDefinition& mission : missions) {
        if (mission.missionId.empty() || mission.season < 0 || mission.season >= 3 ||
            mission.level < 0 || mission.level >= 10) {
            error = "The campaign contains a mission with an invalid stable ID or coordinate.";
            return false;
        }
        const bool completed = progress.levelCompleted[mission.season][mission.level] != 0;
        const char* status = completed ? "completed" :
            (progress.inProgress[mission.season][mission.level] ? "in_progress" : "unlocked");
        const int completionCount = initializeMissionHistory && completed ? 1 : 0;
        const int stars = initializeMissionHistory && completed
            ? (progress.taskCompleted[mission.season][mission.level] ? 2 : 1) : 0;
        sqlite3_reset(missionRow.get());
        sqlite3_clear_bindings(missionRow.get());
        if (!bindText(db_, missionRow.get(), 1, gameId, error) ||
            !bindText(db_, missionRow.get(), 2, mission.missionId, error) ||
            !bindText(db_, missionRow.get(), 3, status, error) ||
            !bindInt(db_, missionRow.get(), 4, completionCount, error) ||
            !bindInt(db_, missionRow.get(), 5, stars, error) ||
            !stepDone(db_, missionRow.get(), error)) return false;
    }
    return true;
}

bool PlayerDatabase::InsertAchievement(const std::string& gameId,
                                       const std::string& achievementId,
                                       const std::string& missionId,
                                       const std::string& value,
                                       std::string& error) {
    Statement statement(db_,
        "INSERT OR IGNORE INTO player_achievements(game_id,achievement_id,mission_id,achievement_value,earned_at) "
        "VALUES(?1,?2,?3,?4,strftime('%Y-%m-%dT%H:%M:%fZ','now'))", error);
    if (!statement.valid() || !bindText(db_, statement.get(), 1, gameId, error) ||
        !bindText(db_, statement.get(), 2, achievementId, error) ||
        !bindText(db_, statement.get(), 3, missionId, error) ||
        !bindText(db_, statement.get(), 4, value, error) || !stepDone(db_, statement.get(), error)) return false;
    return true;
}

} // namespace skyline
