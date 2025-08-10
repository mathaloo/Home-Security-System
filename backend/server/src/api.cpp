#include "../include/api.hpp"
#include <crow/common.h>
#include <crow/json.h>
#include <utility>

//
//
//

crow::App<API::CORS> API::_restful_app;
std::unordered_map<crow::websocket::connection*, bool> API::_streamers;

//
//
//

void API::initialize() {
    CameraManager::initialize();

    _restful_app.port(8888);

    // Websocket routes

    CROW_ROUTE(_restful_app, "/wss/stream/<string>")
        .websocket(&_restful_app)
        .onaccept(stream_onaccept)
        .onopen(stream_onopen)
        .onmessage(stream_onmessage)
        .onclose(stream_onclose);

    CROW_ROUTE(_restful_app, "/wss/camera/<string>")
        .websocket(&_restful_app)
        .onaccept(camera_onaccept)
        .onopen(camera_onopen)
        .onmessage(camera_onmessage);

    CROW_ROUTE(_restful_app, "/api/camera/all")(camera_all);
    CROW_ROUTE(_restful_app, "/api/camera/info").methods("POST"_method)(camera_info);
    CROW_ROUTE(_restful_app, "/api/camera/update").methods("POST"_method)(camera_update);
    
    CROW_ROUTE(_restful_app, "/api/account/login").methods("POST"_method)(account_login);
    CROW_ROUTE(_restful_app, "/api/account/register").methods("POST"_method)(account_register);
    CROW_ROUTE(_restful_app, "/api/account/update").methods("POST"_method)(account_update);
    CROW_ROUTE(_restful_app, "/api/account/me")(account_me);
}

bool API::is_request_authorized(
    const crow::request& req
) {
    auto iter = req.headers.find("Authorization");
    return !(iter == req.headers.end() || !Auth::is_token_valid(iter->second));
}

//
//
//

template <typename... VarArgs>
crow::response API::error(
    crow::status status,
    const std::string &fmt,
    VarArgs &&...args
) {
    return crow::response(status, crow::json::wvalue({{"message", fmt::format(fmt, std::forward<VarArgs>(args)...)}}));
}

//
//  WSS
//

bool API::stream_onaccept(
    const crow::request& req,
    void** userdata
) {
    std::string url_substr = "/wss/stream/";
    std::string camera_id = req.url.substr(url_substr.size());

    Database::CameraStorage* pcam = CameraManager::get_camera(camera_id);

    if (pcam == nullptr) {
        CROW_LOG_INFO << "Streamer Requested A Camera That Doesn't Exist";
        return false;
    } 

    *userdata = pcam;

    CROW_LOG_INFO << "Streamer [" << pcam->id << "] Accepted";

    return true;    
}

void API::stream_onopen(
    crow::websocket::connection& conn
) {
    CROW_LOG_INFO << "Streamer Connected: " << conn.get_remote_ip();
    _streamers.insert(std::make_pair(&conn, true));
}

void API::stream_onmessage(
    crow::websocket::connection& conn,
    const std::string& data,
    bool is_binary
) {
}

void API::stream_onclose(
    crow::websocket::connection& conn, 
    const std::string& reason,
    uint16_t with_status_code
) {
    CROW_LOG_INFO << "Streamer Disconnected: " << conn.get_remote_ip() << " Reason: " << reason;
    _streamers.erase(&conn);
}

bool API::camera_onaccept(
    const crow::request& req, 
    void** userdata
) {
    std::string url_substr = "/wss/camera/";
    std::string camera_id = req.url.substr(url_substr.size());

    Database::CameraStorage* pcam = CameraManager::get_camera(camera_id);

    *userdata = pcam;

    CROW_LOG_INFO << "Camera [" << camera_id << "] Accepted";

    return true;    
}

void API::camera_onopen(
    crow::websocket::connection& conn
) {
}

void API::camera_onmessage(
    crow::websocket::connection& conn,
    const std::string& data,
    bool is_binary
) {
    Database::CameraStorage* pcam = reinterpret_cast<Database::CameraStorage*>(conn.userdata());

    if (pcam == nullptr) {
        CROW_LOG_WARNING << "Unknown Camera Sent Data";
        return;
    }

    if (is_binary) {
        CROW_LOG_WARNING << "Camera [" << pcam->id << "] Sent Binary Data";
        return;
    }
    
    Message message;

    if (!Message::deserialize(data, message) || !message.is_frame()) {
        CROW_LOG_WARNING << "Camera [" << pcam->id << "] Sent Invalid Data";
        return;
    } 

    for (auto streamer : _streamers) {
        Database::CameraStorage* streamer_pcam = reinterpret_cast<Database::CameraStorage*>(streamer.first->userdata());

//        if (streamer_pcam->id() == message.frame()->camera_id) {
            streamer.first->send_text(data);
//        }
    }   
}

//
//  Camera
//

crow::response API::camera_all(
    const crow::request& req
) {
    if (!is_request_authorized(req)) {
        return error(crow::status::UNAUTHORIZED, "Invalid Token");
    }

    auto cameras = CameraManager::get_cameras();

    crow::json::wvalue::list jsonList;

    for (auto camera : cameras) {
        CROW_LOG_INFO << "Camera GOT = " << camera.id;
        jsonList.push_back({
            { "id", camera.id}, 
            { "name", camera.name }
        });
    }

    return crow::json::wvalue({
        { "cameras", jsonList } 
    });
}

crow::response API::camera_info(
    const crow::request& req
) {
    if (!is_request_authorized(req)) {
        return error(crow::status::UNAUTHORIZED, "Invalid Token");
    }

    auto json = crow::json::load(req.body);
    
    if (!json) {
        return error(crow::status::BAD_REQUEST, "Invalid Data");
    }

    if (!json.has("id")) {
        return error(crow::status::BAD_REQUEST, "Missing Id");
    }

    auto id_rstr = json["id"].s();

    if (!CameraManager::has_camera(id_rstr)) {
        return error(crow::status::BAD_REQUEST, "Invalid Camera Id");
    }

    auto* pcam = CameraManager::get_camera(id_rstr);

    return crow::json::wvalue({
        { "id",   pcam->id   },
        { "name", pcam->name }
    });
}

crow::response API::camera_update(
    const crow::request& req
) {
    if (!is_request_authorized(req)) {
        return error(crow::status::UNAUTHORIZED, "Invalid Token");
    }

    if (!is_request_authorized(req)) {
        return error(crow::status::UNAUTHORIZED, "Invalid Token");
    }

    auto json = crow::json::load(req.body);
    
    if (!json) {
        return error(crow::status::BAD_REQUEST, "Invalid Data");
    }

    if (!json.has("id")) {
        return error(crow::status::BAD_REQUEST, "Missing Id");
    }

    if (!json.has("name")) {
        return error(crow::status::BAD_REQUEST, "Missing name");
    }


    auto id_rstr = json["id"].s();

    if (!CameraManager::has_camera(id_rstr)) {
        return error(crow::status::BAD_REQUEST, "Invalid Camera Id");
    }

    auto camera = *CameraManager::get_camera(id_rstr);

    camera.name = json["name"].s();

    CameraManager::update_camera(camera);

    return crow::response(crow::status::OK);
}

//
//  Account
//

crow::response API::account_login(
    const crow::request &req
) {
    auto json = crow::json::load(req.body);

    if (!json) {
        return error(crow::status::BAD_REQUEST, "Invalid Data");
    }

    if (!json.has("username")) {
        return error(crow::status::BAD_REQUEST, "Missing Username");
    }

    if (!json.has("password")) {
        return error(crow::status::BAD_REQUEST, "Missing Password");
    }

    auto username_rstr = json["username"].s();
    auto password_rstr = json["password"].s();

    Database::UserStorage user;

    if (!Database::get_user(username_rstr, user) || user.password != password_rstr) {
        return error(crow::status::UNAUTHORIZED, "Invalid Login Details");
    }

    // generate and send auth token

    return crow::json::wvalue({
        { "Authorization", Auth::generate_token(user) }
    });
}

crow::response API::account_register(
    const crow::request &req
) { 
    auto json = crow::json::load(req.body);

    if (!json) {
        return error(crow::status::BAD_REQUEST, "Invalid Json");
    }

    if (!json.has("username")) {
        return error(crow::status::BAD_REQUEST, "Invalid Username");
    }

    if (!json.has("password")) {
        return error(crow::status::BAD_REQUEST, "Invalid Password");
    }

    int admin_user_count = Database::admin_user_count();

    if (admin_user_count != 0) {
        return error(crow::status::UNAUTHORIZED, "Unable To Create Account");
    }

    Database::UserStorage user;

    user.username = json["username"].s();
    user.password = json["password"].s();
    user.is_admin = 1;

    Database::add_user(user);

    return account_login(req);
}

crow::response API::account_update(
    const crow::request& req
) {
    if (!is_request_authorized(req)) {
        return error(crow::status::UNAUTHORIZED, "Invalid Token");
    }

    return crow::response(crow::status::OK);
}

crow::response API::account_me(
    const crow::request& req
) {
    if (!is_request_authorized(req)) {
        return error(crow::status::UNAUTHORIZED, "Invalid Token");
    }

    Database::UserStorage user;
    auto iter = req.headers.find("Authorization");

    if (!Auth::get_user_from_token(iter->second, user)) {
        return error(crow::status::UNAUTHORIZED, "Invalid Token");
    }

    return crow::json::wvalue({
        { "username", user.username },
        { "is_admin", user.is_admin }
    });
}