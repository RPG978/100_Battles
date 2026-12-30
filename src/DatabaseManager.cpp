#include "DatabaseManager.h"
#include "Enemy.h"
#include "Item.h"
#include "ItemFactory.h"

#include <sqlite3.h>

#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

namespace
{
    void validateRecord(
        int id,
        const std::string& name,
        int minLevel,
        int maxLevel,
        const std::string& recordType)
    {
        if (id <= 0)
        {
            throw std::runtime_error(
                "Invalid " + recordType +
                " ID: " + std::to_string(id)
            );
        }

        if (name.empty())
        {
            throw std::runtime_error(
                "Empty name for " + recordType +
                " ID: " + std::to_string(id)
            );
        }

        if (minLevel < 1 || maxLevel < minLevel)
        {
            throw std::runtime_error(
                "Invalid level range for " + recordType +
                " ID: " + std::to_string(id)
            );
        }
    }
}

bool DatabaseManager::isOpen() const
{
    return connection != nullptr;
}

DatabaseManager::DatabaseManager(const std::string& dbPath)
{
    int result = sqlite3_open(dbPath.c_str(), &connection);

    if (result != SQLITE_OK)
    {
        std::cerr
            << "[ERROR] Failed to open database: "
            << (connection ? sqlite3_errmsg(connection)
                : "Unknown SQLite error")
            << '\n';

        if (connection)
        {
            sqlite3_close(connection);
            connection = nullptr;
        }
    }
}

DatabaseManager::~DatabaseManager()
{
    if (connection)
    {
        sqlite3_close(connection);
        connection = nullptr;
    }
}

std::map<int, Enemy> DatabaseManager::loadEnemies()
{
    if (!isOpen())
    {
        throw std::runtime_error(
            "Cannot load enemies: database connection is not open.");
    }

    std::map<int, Enemy> enemies;

    const char* sql =
        "SELECT id, name, base_health, base_attack, base_defense, "
        "attack_element, defense_element, counter_element, "
        "rarity, min_level, max_level "
        "FROM enemies;";

    // --------------------------------------------------------
    // Prepare SQL Statement
    // --------------------------------------------------------

    sqlite3_stmt* rawStmt = nullptr;

    int rc = sqlite3_prepare_v2(
        connection,
        sql,
        -1,
        &rawStmt,
        nullptr
    );

    // RAII: automatically finalize the statement on every exit path.
    using StatementPtr =
        std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)>;

    StatementPtr stmt(rawStmt, sqlite3_finalize);

    if (rc != SQLITE_OK)
    {
        throw std::runtime_error(
            "Failed to prepare enemies query: " +
            std::string(sqlite3_errmsg(connection))
        );
    }

    // --------------------------------------------------------
    // Load Enemy Records
    // --------------------------------------------------------

    while ((rc = sqlite3_step(stmt.get())) == SQLITE_ROW)
    {
        const int id =
            sqlite3_column_int(stmt.get(), 0);

        const std::string name =
            sqlite3_column_type(stmt.get(), 1) == SQLITE_NULL
            ? ""
            : reinterpret_cast<const char*>(
                sqlite3_column_text(stmt.get(), 1));

        const int base_health =
            sqlite3_column_int(stmt.get(), 2);

        const int base_attack =
            sqlite3_column_int(stmt.get(), 3);

        const int base_defense =
            sqlite3_column_int(stmt.get(), 4);

        const std::string attack_element =
            sqlite3_column_type(stmt.get(), 5) == SQLITE_NULL
            ? ""
            : reinterpret_cast<const char*>(
                sqlite3_column_text(stmt.get(), 5));

        const std::string defense_element =
            sqlite3_column_type(stmt.get(), 6) == SQLITE_NULL
            ? ""
            : reinterpret_cast<const char*>(
                sqlite3_column_text(stmt.get(), 6));

        const std::string counter_element =
            sqlite3_column_type(stmt.get(), 7) == SQLITE_NULL
            ? ""
            : reinterpret_cast<const char*>(
                sqlite3_column_text(stmt.get(), 7));

        const int rarity =
            sqlite3_column_int(stmt.get(), 8);

        const int min_level =
            sqlite3_column_int(stmt.get(), 9);

        const int max_level =
            sqlite3_column_int(stmt.get(), 10);

        validateRecord(
            id,
            name,
            min_level,
            max_level,
            "enemy"
        );

        if (rarity < 1)
        {
            throw std::runtime_error(
                "Invalid enemy rarity for ID " +
                std::to_string(id) +
                ": " + std::to_string(rarity)
            );
        }

        // Enemy health must be positive.
        // Attack and defense cannot be negative.
        if (base_health < 1 ||
            base_attack < 0 ||
            base_defense < 0)
        {
            throw std::runtime_error(
                "Invalid enemy statistics for ID: " +
                std::to_string(id)
            );
        }

        Stats stats{};
        stats.health = base_health;
        stats.attack = base_attack;
        stats.defense = base_defense;

        Enemy enemy(
            id,
            name,
            stats,
            attack_element,
            defense_element,
            counter_element,
            rarity,
            min_level,
            max_level
        );

        // Reject duplicate enemy IDs.
        const bool inserted =
            enemies.emplace(id, std::move(enemy)).second;

        if (!inserted)
        {
            throw std::runtime_error(
                "Duplicate enemy ID: " + std::to_string(id)
            );
        }
    }

    // --------------------------------------------------------
    // Validate Query Completion
    // --------------------------------------------------------

    if (rc != SQLITE_DONE)
    {
        throw std::runtime_error(
            "Enemies query execution failed: " +
            std::string(sqlite3_errmsg(connection))
        );
    }

    return enemies;
}

std::map<int, std::unique_ptr<Item>> DatabaseManager::loadItems()
{
    if (!isOpen())
    {
        throw std::runtime_error(
            "Cannot load items: database connection is not open.");
    }

    std::map<int, std::unique_ptr<Item>> items;

    const char* sql =
        "SELECT id, type, name, base_attack, base_defense, base_health, "
        "element, rarity, min_level, max_level "
        "FROM items;";

    // --------------------------------------------------------
    // Prepare SQL Statement
    // --------------------------------------------------------

    sqlite3_stmt* rawStmt = nullptr;

    int rc = sqlite3_prepare_v2(
        connection,
        sql,
        -1,
        &rawStmt,
        nullptr
    );

    // RAII: automatically finalize the statement on every exit path.
    using StatementPtr =
        std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)>;

    StatementPtr stmt(rawStmt, sqlite3_finalize);

    if (rc != SQLITE_OK)
    {
        throw std::runtime_error(
            "Failed to prepare items query: " +
            std::string(sqlite3_errmsg(connection))
        );
    }

    // --------------------------------------------------------
    // Load Item Records
    // --------------------------------------------------------

    while ((rc = sqlite3_step(stmt.get())) == SQLITE_ROW)
    {
        const int id = sqlite3_column_int(stmt.get(), 0);

        const std::string type =
            sqlite3_column_type(stmt.get(), 1) == SQLITE_NULL
            ? ""
            : reinterpret_cast<const char*>(
                sqlite3_column_text(stmt.get(), 1));

        const std::string name =
            sqlite3_column_type(stmt.get(), 2) == SQLITE_NULL
            ? ""
            : reinterpret_cast<const char*>(
                sqlite3_column_text(stmt.get(), 2));

        const int base_attack =
            sqlite3_column_int(stmt.get(), 3);

        const int base_defense =
            sqlite3_column_int(stmt.get(), 4);

        const int base_health =
            sqlite3_column_int(stmt.get(), 5);

        const std::string element =
            sqlite3_column_type(stmt.get(), 6) == SQLITE_NULL
            ? ""
            : reinterpret_cast<const char*>(
                sqlite3_column_text(stmt.get(), 6));

        const int rarity =
            sqlite3_column_int(stmt.get(), 7);

        const int min_level =
            sqlite3_column_int(stmt.get(), 8);

        const int max_level =
            sqlite3_column_int(stmt.get(), 9);

        validateRecord(
            id,
            name,
            min_level,
            max_level,
            "item"
        );

        if (rarity < 1)
        {
            throw std::runtime_error(
                "Invalid equipment rarity for ID " +
                std::to_string(id) +
                ": " + std::to_string(rarity)
            );
        }

        if (base_health < 0 ||
            base_attack < 0 ||
            base_defense < 0)
        {
            throw std::runtime_error(
                "Invalid equipment statistics for ID: " +
                std::to_string(id)
            );
        }

        Stats stats{};
        stats.attack = base_attack;
        stats.defense = base_defense;
        stats.health = base_health;

        // Factory constructs the appropriate derived Item type.
        // Unknown types throw and abort initialization.
        auto item = ItemFactory::createItem(
            type,
            id,
            name,
            stats,
            element,
            rarity,
            min_level,
            max_level
        );

        // Reject invalid factory results.
        if (!item)
        {
            throw std::runtime_error(
                "ItemFactory returned null for item ID: " +
                std::to_string(id)
            );
        }

        // Reject duplicate identifiers rather than silently skipping.
        const bool inserted =
            items.emplace(id, std::move(item)).second;

        if (!inserted)
        {
            throw std::runtime_error(
                "Duplicate item ID: " + std::to_string(id)
            );
        }
    }

    // --------------------------------------------------------
    // Validate Query Completion
    // --------------------------------------------------------

    if (rc != SQLITE_DONE)
    {
        throw std::runtime_error(
            "Items query execution failed: " +
            std::string(sqlite3_errmsg(connection))
        );
    }

    return items;
}