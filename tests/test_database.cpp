#include <catch2/catch_test_macros.hpp>

#include "DatabaseManager.h"
#include "Item.h"

#include <sqlite3.h>

#include <memory>
#include <stdexcept>
#include <string>


// ============================================================
// Database Test Access
// ============================================================

// Provides controlled access to DatabaseManager's connection
// for constructing isolated in-memory test databases.
class DatabaseManagerTestAccess
{
public:
    static sqlite3* getConnection(DatabaseManager& db)
    {
        return db.connection;
    }
};


// ============================================================
// Test Utilities
// ============================================================

static void executeSQL(
    DatabaseManager& db,
    const std::string& sql)
{
    sqlite3* connection =
        DatabaseManagerTestAccess::getConnection(db);

    REQUIRE(connection != nullptr);

    char* errorMessage = nullptr;

    const int result = sqlite3_exec(
        connection,
        sql.c_str(),
        nullptr,
        nullptr,
        &errorMessage
    );

    if (result != SQLITE_OK)
    {
        std::string message =
            errorMessage ? errorMessage : "Unknown SQLite error";

        sqlite3_free(errorMessage);

        throw std::runtime_error(message);
    }
}

TEST_CASE("DatabaseManager rejects missing items table",
    "[database][validation]")
{
    DatabaseManager db(":memory:");

    REQUIRE(db.isOpen());

    REQUIRE_THROWS_AS(
        db.loadItems(),
        std::runtime_error
    );
}

TEST_CASE("DatabaseManager rejects missing enemies table",
    "[database][validation]")
{
    DatabaseManager db(":memory:");

    REQUIRE(db.isOpen());

    REQUIRE_THROWS_AS(
        db.loadEnemies(),
        std::runtime_error
    );
}

TEST_CASE("DatabaseManager rejects unknown item types",
    "[database][factory]")
{
    DatabaseManager db(":memory:");

    REQUIRE(db.isOpen());

    executeSQL(db, R"(
        CREATE TABLE items (
            id INTEGER PRIMARY KEY,
            type TEXT,
            name TEXT,
            base_attack INTEGER,
            base_defense INTEGER,
            base_health INTEGER,
            element TEXT,
            rarity INTEGER,
            min_level INTEGER,
            max_level INTEGER
        );

        INSERT INTO items VALUES (
            1, 'potion', 'Invalid Potion',
            0, 0, 10,
            'None', 1, 1, 100
        );
    )");

    REQUIRE_THROWS_AS(
        db.loadItems(),
        std::runtime_error
    );
}

TEST_CASE("DatabaseManager loads valid item records",
    "[database][items]")
{
    DatabaseManager db(":memory:");

    REQUIRE(db.isOpen());

    executeSQL(db, R"(
        CREATE TABLE items (
            id INTEGER PRIMARY KEY,
            type TEXT,
            name TEXT,
            base_attack INTEGER,
            base_defense INTEGER,
            base_health INTEGER,
            element TEXT,
            rarity INTEGER,
            min_level INTEGER,
            max_level INTEGER
        );

        INSERT INTO items VALUES (
            1, 'weapon', 'Test Sword',
            20, 5, 0,
            'Fire', 3, 1, 100
        );

        INSERT INTO items VALUES (
            2, 'armor', 'Test Armor',
            0, 15, 50,
            'Ice', 2, 1, 100
        );
    )");

    auto items = db.loadItems();

    REQUIRE(items.size() == 2);

    REQUIRE(items.at(1)->name == "Test Sword");
    REQUIRE(items.at(1)->stats.attack == 20);
    REQUIRE(items.at(1)->element == "Fire");
    REQUIRE(items.at(1)->rarity == 3);

    REQUIRE(items.at(2)->name == "Test Armor");
    REQUIRE(items.at(2)->stats.defense == 15);
    REQUIRE(items.at(2)->stats.health == 50);
}

TEST_CASE("DatabaseManager finalizes statements after factory failure",
    "[database][raii]")
{
    DatabaseManager db(":memory:");

    REQUIRE(db.isOpen());

    executeSQL(db, R"(
        CREATE TABLE items (
            id INTEGER PRIMARY KEY,
            type TEXT,
            name TEXT,
            base_attack INTEGER,
            base_defense INTEGER,
            base_health INTEGER,
            element TEXT,
            rarity INTEGER,
            min_level INTEGER,
            max_level INTEGER
        );

        INSERT INTO items VALUES (
            1, 'invalid_type', 'Broken Item',
            0, 0, 0,
            'None', 1, 1, 100
        );
    )");

    REQUIRE_THROWS_AS(
        db.loadItems(),
        std::runtime_error
    );

    sqlite3* connection =
        DatabaseManagerTestAccess::getConnection(db);

    // No prepared statements should remain active.
    REQUIRE(sqlite3_next_stmt(connection, nullptr) == nullptr);
}

TEST_CASE("DatabaseManager rejects invalid item level ranges",
    "[database][validation]")
{
    DatabaseManager db(":memory:");

    REQUIRE(db.isOpen());

    executeSQL(db, R"(
        CREATE TABLE items (
            id INTEGER PRIMARY KEY,
            type TEXT,
            name TEXT,
            base_attack INTEGER,
            base_defense INTEGER,
            base_health INTEGER,
            element TEXT,
            rarity INTEGER,
            min_level INTEGER,
            max_level INTEGER
        );

        INSERT INTO items VALUES (
            1, 'weapon', 'Invalid Sword',
            20, 5, 0,
            'Fire', 3, 50, 10
        );
    )");

    REQUIRE_THROWS_AS(
        db.loadItems(),
        std::runtime_error
    );
}

TEST_CASE("DatabaseManager rejects empty enemy names",
    "[database][validation]")
{
    DatabaseManager db(":memory:");

    REQUIRE(db.isOpen());

    executeSQL(db, R"(
        CREATE TABLE enemies (
            id INTEGER PRIMARY KEY,
            name TEXT,
            base_health INTEGER,
            base_attack INTEGER,
            base_defense INTEGER,
            attack_element TEXT,
            defense_element TEXT,
            counter_element TEXT,
            rarity INTEGER,
            min_level INTEGER,
            max_level INTEGER
        );

        INSERT INTO enemies VALUES (
            1, '',
            100, 20, 10,
            'None', 'None', 'None',
            1, 1, 100
        );
    )");

    REQUIRE_THROWS_AS(
        db.loadEnemies(),
        std::runtime_error
    );
}

TEST_CASE("DatabaseManager accepts higher enemy rarity",
    "[database][validation]")
{
    DatabaseManager db(":memory:");

    REQUIRE(db.isOpen());

    executeSQL(db, R"(
        CREATE TABLE enemies (
            id INTEGER PRIMARY KEY,
            name TEXT,
            base_health INTEGER,
            base_attack INTEGER,
            base_defense INTEGER,
            attack_element TEXT,
            defense_element TEXT,
            counter_element TEXT,
            rarity INTEGER,
            min_level INTEGER,
            max_level INTEGER
        );

        INSERT INTO enemies VALUES (
            1, 'High Rarity Enemy',
            100, 20, 10,
            'None', 'None', 'None',
            7, 1, 100
        );
    )");

    auto enemies = db.loadEnemies();

    REQUIRE(enemies.size() == 1);
    REQUIRE(enemies.at(1).getRarity() == 7);
}

TEST_CASE("DatabaseManager accepts rarity 20 equipment",
    "[database][validation]")
{
    DatabaseManager db(":memory:");

    REQUIRE(db.isOpen());

    executeSQL(db, R"(
        CREATE TABLE items (
            id INTEGER PRIMARY KEY,
            type TEXT,
            name TEXT,
            base_attack INTEGER,
            base_defense INTEGER,
            base_health INTEGER,
            element TEXT,
            rarity INTEGER,
            min_level INTEGER,
            max_level INTEGER
        );

        INSERT INTO items VALUES (
            1, 'weapon', 'Legendary Sword',
            100, 20, 0,
            'Fire', 20, 1, 999
        );
    )");

    auto items = db.loadItems();

    REQUIRE(items.size() == 1);
    REQUIRE(items.at(1)->rarity == 20);
}