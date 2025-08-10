#include "../include/cameramanager.hpp"

std::unordered_map<std::string, std::shared_ptr<Database::CameraStorage>> CameraManager::_cameras = { };

bool CameraManager::has_camera(const std::string& id) {
    return _cameras.find(id) != _cameras.end();
}

Database::CameraStorage* CameraManager::get_camera(const std::string& id) {
    auto iter = _cameras.find(id);

    if (iter == _cameras.end()) {
        auto pcam = std::make_shared<Database::CameraStorage>();
        pcam->id = id;
        pcam->name = id;

        _cameras[id] = pcam;
        
        Database::add_camera(*pcam.get());
        
        return pcam.get();
    }

    return iter->second.get();
}

void CameraManager::update_camera(
    const Database::CameraStorage& camera
) {
    if (!has_camera(camera.id))
        return;

    *_cameras[camera.id] = camera;
    Database::update_camera(camera);
}

std::vector<Database::CameraStorage> CameraManager::get_cameras() {
    std::vector<Database::CameraStorage> ids;

    ids.reserve(_cameras.size());

    for (auto& entry : _cameras) {
        ids.push_back(*entry.second);
    }

    return ids;
}

void CameraManager::initialize() {
    Database::initialize();

    auto cameras = Database::get_cameras();

    for (auto camera : cameras) {
        _cameras[camera.id] = std::make_shared<Database::CameraStorage>(camera);
    }
}
