#pragma once

#include <map>
#include <memory>
#include <string>

#include "Enemy.h"
#include "Item.h"

struct sqlite3;

class DatabaseManagerTestAccess;

// Manages the SQLite connection and loads game definitions.
//
// Owns the database connection.
// Loaded enemies are returned by value.
// Loaded items transfer ownership through unique_ptr.
class DatabaseManager
{
public:
    // Construction and destruction
    explicit DatabaseManager(const std::string& dbPath);
    ~DatabaseManager();

    // Data loading
    std::map<int, Enemy> loadEnemies();
    std::map<int, std::unique_ptr<Item>> loadItems();

    // Connection state
    bool isOpen() const;

private:
    friend class DatabaseManagerTestAccess;

    sqlite3* connection = nullptr;

    DatabaseManager(const DatabaseManager&) = delete;
    DatabaseManager& operator=(const DatabaseManager&) = delete;
};