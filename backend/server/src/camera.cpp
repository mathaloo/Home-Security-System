#include "../include/camera.hpp"

std::unordered_map<std::string, std::shared_ptr<Camera>> CameraManager::_cameras = { };

Camera* CameraManager::make_camera(const std::string& id) {
    auto camera_ptr = std::make_shared<Camera>(id);
    _cameras[id] = camera_ptr;
    return camera_ptr.get();
}

Camera* CameraManager::get_camera(const std::string& id) {
    auto iter = _cameras.find(id);

    if (iter == _cameras.end()) {
        return nullptr;
    }
    
    return iter->second.get();
}

std::vector<std::string> CameraManager::camera_ids() {
    std::vector<std::string> ids;

    ids.reserve(_cameras.size());

    for (auto& entry : _cameras) {
        ids.push_back(entry.first);
    }

    return ids;
}