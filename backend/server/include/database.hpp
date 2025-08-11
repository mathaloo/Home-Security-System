#include <SQLiteCpp/Database.h>
#include <SQLiteCpp/SQLiteCpp.h>

#include <vector>

#pragma once

class Database {

    static const char* _sqlite_path;
    static SQLite::Database _instance;

public:
    struct UserStorage {
        int id;
        std::string username;
        std::string password;
        int is_admin;
    };

    struct CameraStorage {
        std::string id;
        std::string name;
    };

    static void initialize();

    static int user_count();

    static int admin_user_count();

    static void add_user(
        const UserStorage& user
    );

    static void update_user(
        const UserStorage& user
    );

    static bool get_user(
        const std::string& username,
        UserStorage& user
    );

    static void add_camera(
        const CameraStorage& camera
    );

    static void update_camera(
        const CameraStorage& camera
    );

    static bool get_camera(
        const std::string& id,
        CameraStorage& out
    );

    static std::vector<CameraStorage> get_cameras();
};
