#include <unordered_map>
#include <string>
#include <list>
#include <ctime>

#include "database.hpp"
#pragma once

class Auth {

    using token_set = std::unordered_map<std::string, std::tuple<Database::User, time_t>>;

    static token_set _token_set;
    static time_t _expiration_time;

public:

    static std::string generate_token(const Database::User& user);

    static bool is_token_valid(
        const std::string& token
    );

};