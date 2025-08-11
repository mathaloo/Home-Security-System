#include "../include/database.hpp"
#include <SQLiteCpp/Database.h>
#include <SQLiteCpp/Statement.h>

const char* Database::_sqlite_path = "database.sqlite3";

SQLite::Database Database::_instance = SQLite::Database(
    Database::_sqlite_path, 
    SQLite::OPEN_READWRITE | SQLite::OPEN_CREATE
);

void Database::initialize() {
    _instance.exec("CREATE TABLE IF NOT EXISTS users (id INTEGER PRIMARY KEY AUTOINCREMENT, username TEXT, password TEXT, is_admin INTEGER)");
    _instance.exec("CREATE TABLE IF NOT EXISTS cameras (id TEXT, name TEXT)");
}

int Database::user_count() {
    SQLite::Statement query(_instance, "SELECT COUNT(*) FROM users");

    if (!query.executeStep()) {
        return -1;
    }

    return query.getColumn(0);
}

int Database::admin_user_count() {
    SQLite::Statement query(_instance, "SELECT COUNT(*) FROM users WHERE is_admin = 1");

    if (!query.executeStep()) {
        return -1;
    }

    return query.getColumn(0);
}

void Database::add_user(const UserStorage& user) {
    SQLite::Statement query(_instance, "INSERT INTO users (username, password, is_admin) VALUES (?, ?, ?)");

    query.bind(1, user.username);
    query.bind(2, user.password);
    query.bind(3, user.is_admin);

    query.exec();
}

void Database::update_user(
    const UserStorage& user
) { 
    SQLite::Statement query(_instance, "UPDATE users SET password = ?, is_admin = ? WHERE username = ?");

    query.bind(1, user.password);
    query.bind(2, user.is_admin);
    query.bind(3, user.username);

    query.exec();
}

bool Database::get_user(
    const std::string& username,
    UserStorage& user
) {
    try {
        SQLite::Statement query(_instance, "SELECT * FROM users WHERE username = ?");

        query.bind(1, username);
    
        if (!query.executeStep()) {
            return false;
        }

        user = { 0 };
        user.id = query.getColumn(0);
        user.username = static_cast<const char*>(query.getColumn(1));
        user.password = static_cast<const char*>(query.getColumn(2));
        user.is_admin = query.getColumn(3);

        return true;

    } catch (...) {
        return false;
    }
}

void Database::add_camera(
    const CameraStorage& camera
) {
    SQLite::Statement query(_instance, "INSERT INTO cameras (id, name) VALUES (?, ?)");

    query.bind(1, camera.id);
    query.bind(2, camera.name);

    query.exec();
}

void Database::update_camera(
    const CameraStorage& camera
) { 
    SQLite::Statement query(_instance, "UPDATE cameras SET name = ? WHERE id = ?");

    query.bind(1, camera.name);
    query.bind(2, camera.id);

    query.exec();
}

bool Database::get_camera(
    const std::string& id,
    CameraStorage& out
) {
    try {
        SQLite::Statement query(_instance, "SELECT * FROM cameras WHERE id = ?");

        query.bind(1, id);

        if (!query.executeStep()) {
            return false;
        }

        out.id = static_cast<const char*>(query.getColumn(0));
        out.name = static_cast<const char*>(query.getColumn(1));

        return true;
    } catch (...) {
        return false;
    }
}

std::vector<Database::CameraStorage> Database::get_cameras() {
    std::vector<CameraStorage> cams;

    try {
        SQLite::Statement query(_instance, "SELECT * FROM cameras");

        while (query.executeStep()) {
            cams.push_back({
                static_cast<const char*>(query.getColumn(0)),
                static_cast<const char*>(query.getColumn(1)),
            });
        }
    } catch (...) { }

    return cams;
}