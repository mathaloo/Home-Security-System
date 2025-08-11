#include <unordered_map>
#include <vector>
#include <cstdint>
#include <list>
#include <memory>
#include <thread>
#include <mutex>
#include <string>

#include "database.hpp"

#pragma once

class CameraManager {
    static std::unordered_map<std::string, std::shared_ptr<Database::CameraStorage>> _cameras;

public:
    static bool has_camera(
        const std::string& id
    );

    static Database::CameraStorage* get_camera(
        const std::string& id
    );

    static void update_camera(
        const Database::CameraStorage& camera
    );

    static std::vector<Database::CameraStorage> get_cameras();

    static void initialize();
};