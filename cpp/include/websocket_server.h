#pragma once
#include <string>
#include <thread>
#include <atomic>
#include <set>
#include <mutex>

// Cross-platform WebSocket server (Windows Winsock + Linux POSIX).
// Pushes JSON risk updates to the React dashboard.
class WebSocketServer {
public:
    explicit WebSocketServer(int port = 9001);
    ~WebSocketServer();

    void start();
    void stop();
    void broadcast(const std::string& json_message);

private:
    void        acceptLoop();
    void        handleClient(int client_fd);
    std::string doHandshake(const std::string& request);
    std::string encodeFrame(const std::string& payload);
    std::string sha1Base64(const std::string& input);

    int                port_;
    int                server_fd_;
    std::atomic<bool>  running_{false};
    std::thread        accept_thread_;
    std::set<int>      clients_;
    std::mutex         clients_mutex_;
};
