#pragma once
#include <string>
#include <map>
#include <memory>
#include "Enemy.h"

struct sqlite3;

class DatabaseManagerTestAccess;

class DatabaseManager {
public:
	explicit DatabaseManager(const std::string& dbPath);
	~DatabaseManager();

	std::map<int, Enemy> loadEnemies();
	std::map<int, std::unique_ptr<Item>> loadItems();

	bool isOpen() const;

private:
	friend class DatabaseManagerTestAccess;

	sqlite3* connection = nullptr;

	DatabaseManager(const DatabaseManager&) = delete;
	DatabaseManager& operator=(const DatabaseManager&) = delete;
};