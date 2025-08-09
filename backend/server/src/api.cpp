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

    // GET routes

    CROW_ROUTE(_restful_app, "/api/cameras")(cameras);
    //CROW_ROUTE(_restful_app, "/api/")

    // POST routes

    CROW_ROUTE(_restful_app, "/api/login").methods("POST"_method)(login);
    CROW_ROUTE(_restful_app, "/api/register").methods("POST"_method)(registerr);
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

    Camera* pcam = CameraManager::get_camera(camera_id);

    if (pcam == nullptr) {
        CROW_LOG_INFO << "Streamer Requested A Camera That Doesn't Exist";
        return false;
    } 

    *userdata = pcam;

    CROW_LOG_INFO << "Streamer [" << camera_id << "] Accepted";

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

    Camera* pcam = CameraManager::make_camera(camera_id);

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
    Camera* pcam = reinterpret_cast<Camera*>(conn.userdata());

    if (pcam == nullptr) {
        CROW_LOG_WARNING << "Unknown Camera Sent Data";
        return;
    }

    if (is_binary) {
        CROW_LOG_WARNING << "Camera [" << pcam->id() << "] Sent Binary Data";
        return;
    }
    
    Message message;

    if (!Message::deserialize(data, message) || !message.is_frame()) {
        CROW_LOG_WARNING << "Camera [" << pcam->id() << "] Sent Invalid Data";
        return;
    } 

    pcam->update_frame(
        message.frame()->frame.begin(),
        message.frame()->frame.end()
    );

    for (auto streamer : _streamers) {
        Camera* streamer_pcam = reinterpret_cast<Camera*>(streamer.first->userdata());

//        if (streamer_pcam->id() == message.frame()->camera_id) {
            streamer.first->send_text(data);
//        }
    }   
}

//
//  GET handlers
//

crow::response API::cameras(
    const crow::request& req
) {
    if (!is_request_authorized(req)) {
        return error(crow::status::UNAUTHORIZED, "Invalid Token");
    }

    auto camera_ids = CameraManager::camera_ids();

    return crow::json::wvalue({
        { "camera_ids", crow::json::wvalue::list(camera_ids.begin(), camera_ids.end()) } 
    });
}

//
//  POST handlers
//

crow::response API::login(
    const crow::request &req
) {
    // TODO: security: (D)DOS protection

    auto json = crow::json::load(req.body);

    // validate json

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

    // fetch user information

    auto username = std::string(username_rstr.begin(), username_rstr.end());
    auto password = std::string(password_rstr.begin(), password_rstr.end());

    Database::User user;

    // TODO: security: hashing

    if (!Database::get_user(username, user) || user.password != password) {
        return error(crow::status::UNAUTHORIZED, "Invalid Login Details");
    }

    // generate and send auth token

    return crow::json::wvalue({
        { "Authorization", Auth::generate_token(user) }
    });
}

crow::response API::registerr(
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

    Database::User user;

    user.username = json["username"].s();
    user.password = json["password"].s();
    user.is_admin = 1;

    Database::add_user(user);

    return login(req);
}
