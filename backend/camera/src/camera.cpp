#include <ixwebsocket/IXWebSocket.h>
#include <opencv2/opencv.hpp>

#include <iostream>
#include <string>
#include <vector>
#include <thread>
#include <fstream>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include <message.hpp>

#include "uuid.hpp"
#include "constants.hpp"

cv::VideoCapture capture_device;
int broadcast_socket;
std::string id;
struct sockaddr_in server_addr;

bool initialize(int argc, char** argv) {
    printf("Initializing...\n");

    broadcast_socket = socket(AF_INET, SOCK_DGRAM, 0);
    
    if (broadcast_socket != -1) {
        int broadcast = INT_MAX;
        
        if (setsockopt(broadcast_socket, SOL_SOCKET, SO_BROADCAST, &broadcast, sizeof(int)) == 0) {
            
            struct sockaddr_in broadcast_addr;
            broadcast_addr.sin_family = AF_INET;
            broadcast_addr.sin_port = htons(BEACON_PORT);
            broadcast_addr.sin_addr.s_addr = INADDR_BROADCAST;
            
            bind(broadcast_socket, (struct sockaddr*)&broadcast_addr, sizeof(broadcast_addr));
        }
    }

    if (argc > 1) {
        if (inet_aton(argv[1], &server_addr.sin_addr) != 1) {
            server_addr.sin_addr.s_addr = INADDR_ANY;
        } else {
            server_addr.sin_family = AF_INET;
            server_addr.sin_port = htons(BEACON_PORT);
        }
    }

    if (argc > 2) {
        char* endp = nullptr;
        int seed = strtol(argv[2], &endp, 10);

        if (*endp == '\0') {
            id = Uuid::random(seed).str();
        }
    }

    if (id.size() == 0) {
        id = Uuid::machine().str();
    }

    return true;
}

struct sockaddr_in listen_for_server() {
    printf("Listening For Server...\n");

    char buffer[65536];
    size_t buffer_len = 65536;

    struct sockaddr_in addr_in;
    socklen_t addr_len = sizeof(struct sockaddr);

    while (true) {
        printf("Recieving from\n");

        int ret = recvfrom(broadcast_socket, buffer, buffer_len, 0, (struct sockaddr*)&addr_in, &addr_len);
    
        printf("Got %s\n", std::string(buffer, ret).c_str());

        if (ret <= 0) {
            addr_in.sin_addr.s_addr == INADDR_NONE;
            break;
        }

        Message out;

        if (Message::deserialize(std::string(buffer, ret), out) && out.is_beacon() 
            && out.beacon()->shibboleth == SERVER_SHIBBOLETH) {
            break;
        }
    }

    return addr_in;
}


int main(int argc, char** argv) {

    if (!initialize(argc, argv)) {
        printf("Unable To Initialize\nExiting...\n");
        //return errno;
    }

    if (server_addr.sin_addr.s_addr == INADDR_NONE) {
        server_addr = listen_for_server();
    }

    if (server_addr.sin_addr.s_addr == INADDR_NONE) {
        printf("Unable To Find Server\nExiting...\n");
        return errno;
    }

    std::string server_url = "ws://";
    server_url += inet_ntoa(server_addr.sin_addr);
    server_url += ":8888/wss/camera/";
    server_url += id;

    printf("ID = %s\n", id.c_str());

    cv::Mat image = cv::imread("banana.jpg", cv::IMREAD_COLOR);

    ix::WebSocket ws;
    ws.setUrl(server_url);
    ws.setOnMessageCallback([](const ix::WebSocketMessagePtr& msg) {
        if (msg->type == ix::WebSocketMessageType::Open)
            printf("Connected To Server\n");
        else if (msg->type == ix::WebSocketMessageType::Error)
            printf("Connection Error: %s\n", msg->errorInfo.reason.c_str());
        fflush(stdout);
    });
    ws.start();
    
    while (true) {
        cv::Mat frame;

        frame = image;

        Message frame_msg = Message::make_frame(id, frame);

        std::string message;

        if (!Message::serialize(frame_msg, message)) {
            printf("Failed To Serialize Frame\nExiting...\n");
            break;
        }

        ws.sendText(message);

        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}