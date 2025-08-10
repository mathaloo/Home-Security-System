#include <iostream>
#include <cstdio>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <crow.h>
#include <crow/app.h>
#include <thread>

#include "constants.hpp"

#include "../include/database.hpp"
#include "../include/api.hpp"

bool broadcast_flag = true;
std::thread broadcast_th;

void broadcast_task(bool& flag) {
    int sock = socket(AF_INET, SOCK_DGRAM, 0);

    if (sock == -1) {
        flag = false;
        return;
    }

    CROW_LOG_INFO << "Beacon Socket Created";

    int broadcast_opt = INT_MAX;

    if (setsockopt(sock, SOL_SOCKET, SO_BROADCAST, &broadcast_opt, sizeof(int)) != 0) {
        flag = false;
        return;
    } 

    CROW_LOG_INFO << "Beacon Options Setup";

    struct sockaddr_in addr;
    
    addr.sin_addr.s_addr = INADDR_BROADCAST;
    addr.sin_port = htons(BEACON_PORT);
    addr.sin_family = AF_INET;

    Message beacon = Message::make_beacon(SERVER_SHIBBOLETH);
    std::string beacon_string;

    if (!Message::serialize(beacon, beacon_string)) {
        flag = false;
        return;
    }

    CROW_LOG_INFO << "Beacon Message Created";

    time_t last = 0;

    while (flag) {
        time_t now = time(nullptr);

        if (now - last < 3) {
            continue;
        }

        CROW_LOG_INFO << "Sending Beacon";

        int ret = sendto(sock, beacon_string.c_str(), beacon_string.size(), 
            0, (struct sockaddr*)&addr, sizeof(struct sockaddr));

        if (ret <= 0) {
            CROW_LOG_INFO << "Failed To Send Beacon";
            flag = false;
        }

        last = now;
    }

    flag = false;
}

void initialize() {
    API::initialize();
}

int main() {
    initialize();

    atexit([]() -> void {
        broadcast_flag = false;
        while (!broadcast_th.joinable());
        broadcast_th.join();
    });

    broadcast_th = std::thread(broadcast_task, std::ref(broadcast_flag));

    API::_restful_app.run();
}
