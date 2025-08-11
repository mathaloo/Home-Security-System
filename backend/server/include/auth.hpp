#include <unordered_map>
#include <string>
#include <list>
#include <ctime>

#include "database.hpp"
#pragma once

class Auth {

    using token_set = std::unordered_map<std::string, std::tuple<Database::UserStorage, time_t>>;

    static token_set _token_set;
    static time_t _expiration_time;

public:

    static std::string generate_token(const Database::UserStorage& user);

    static bool is_token_valid(
        const std::string& token
    );

    static bool get_user_from_token(
        const std::string& token,
        Database::UserStorage& out
    );
};