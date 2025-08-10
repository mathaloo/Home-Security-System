#include "../include/auth.hpp"

//
//

Auth::token_set Auth::_token_set = { };

time_t Auth::_expiration_time = 30 * 60;

//
//

std::string Auth::generate_token(const Database::UserStorage& user) {
    static const char chars[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ01234567890";
    std::string token(20, ' ');

    for (size_t i = 0; i != token.size(); i++) {
        token[i] = chars[rand() % sizeof(chars)];
    }

    time_t expiration = time(nullptr) + _expiration_time;

    _token_set[token] = std::make_tuple(user, expiration);

    return token;
}


bool Auth::is_token_valid(
    const std::string& token
) {
    auto iter = _token_set.find(token);

    if (iter == _token_set.end()) {
        return false;
    }

    return true;
}

bool Auth::get_user_from_token(
    const std::string& token,
    Database::UserStorage& out
) {
    auto iter = _token_set.find(token);

    if (iter == _token_set.end()) {
        return false;
    }

    out = std::get<0>(iter->second);
    
    return true;
}