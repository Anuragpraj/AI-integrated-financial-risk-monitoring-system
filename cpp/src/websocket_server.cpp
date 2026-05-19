#include "websocket_server.h"
#include <iostream>
#include <sstream>
#include <cstring>
#include <array>

// Cross-platform socket headers
#ifdef _WIN32
  #include <winsock2.h>
  #include <ws2tcpip.h>
  #pragma comment(lib, "ws2_32.lib")
  #define CLOSE_SOCKET closesocket
  #define SOCK_NONBLOCK 0
#else
  #include <sys/socket.h>
  #include <netinet/in.h>
  #include <unistd.h>
  #define CLOSE_SOCKET close
  #define MSG_NOSIGNAL 0
#endif

// Pure C++ SHA-1 — no OpenSSL needed (RFC 3174)
static std::array<uint32_t,5> sha1Raw(const std::string& msg) {
    std::array<uint32_t,5> h = {0x67452301,0xEFCDAB89,0x98BADCFE,0x10325476,0xC3D2E1F0};
    std::vector<uint8_t> data(msg.begin(), msg.end());
    uint64_t bit_len = data.size() * 8;
    data.push_back(0x80);
    while (data.size() % 64 != 56) data.push_back(0x00);
    for (int i = 7; i >= 0; --i) data.push_back((bit_len >> (8*i)) & 0xFF);

    for (size_t i = 0; i < data.size(); i += 64) {
        uint32_t w[80];
        for (int j = 0; j < 16; ++j)
            w[j] = (data[i+j*4]<<24)|(data[i+j*4+1]<<16)|(data[i+j*4+2]<<8)|data[i+j*4+3];
        for (int j = 16; j < 80; ++j) {
            uint32_t t = w[j-3]^w[j-8]^w[j-14]^w[j-16];
            w[j] = (t<<1)|(t>>31);
        }
        uint32_t a=h[0],b=h[1],c=h[2],d=h[3],e=h[4];
        for (int j = 0; j < 80; ++j) {
            uint32_t f,k;
            if      (j<20){f=(b&c)|((~b)&d);k=0x5A827999;}
            else if (j<40){f=b^c^d;         k=0x6ED9EBA1;}
            else if (j<60){f=(b&c)|(b&d)|(c&d);k=0x8F1BBCDC;}
            else          {f=b^c^d;         k=0xCA62C1D6;}
            uint32_t tmp=((a<<5)|(a>>27))+f+e+k+w[j];
            e=d;d=c;c=(b<<30)|(b>>2);b=a;a=tmp;
        }
        h[0]+=a;h[1]+=b;h[2]+=c;h[3]+=d;h[4]+=e;
    }
    return h;
}

static std::string base64Encode(const uint8_t* data, size_t len) {
    static const char* chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    for (size_t i = 0; i < len; i += 3) {
        uint32_t b = (data[i]<<16)|((i+1<len?data[i+1]:0)<<8)|(i+2<len?data[i+2]:0);
        out += chars[(b>>18)&0x3F];
        out += chars[(b>>12)&0x3F];
        out += (i+1<len) ? chars[(b>>6)&0x3F] : '=';
        out += (i+2<len) ? chars[b&0x3F]      : '=';
    }
    return out;
}

std::string WebSocketServer::sha1Base64(const std::string& input) {
    auto h = sha1Raw(input);
    uint8_t bytes[20];
    for (int i = 0; i < 5; ++i) {
        bytes[i*4]   = (h[i]>>24)&0xFF;
        bytes[i*4+1] = (h[i]>>16)&0xFF;
        bytes[i*4+2] = (h[i]>>8) &0xFF;
        bytes[i*4+3] =  h[i]     &0xFF;
    }
    return base64Encode(bytes, 20);
}

WebSocketServer::WebSocketServer(int port) : port_(port), server_fd_(-1) {
#ifdef _WIN32
    WSADATA wsa;
    WSAStartup(MAKEWORD(2,2), &wsa);
#endif
}

WebSocketServer::~WebSocketServer() { stop(); }

void WebSocketServer::start() {
    server_fd_ = (int)socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(server_fd_, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family      = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port        = htons(port_);
    bind(server_fd_, (sockaddr*)&addr, sizeof(addr));
    listen(server_fd_, 10);

    running_ = true;
    accept_thread_ = std::thread(&WebSocketServer::acceptLoop, this);
    std::cout << "[WS] WebSocket server on ws://localhost:" << port_ << "\n";
}

void WebSocketServer::stop() {
    running_ = false;
    if (server_fd_ >= 0) { CLOSE_SOCKET(server_fd_); server_fd_ = -1; }
    if (accept_thread_.joinable()) accept_thread_.join();
}

void WebSocketServer::acceptLoop() {
    while (running_) {
        sockaddr_in ca{}; socklen_t len = sizeof(ca);
        int fd = (int)accept(server_fd_, (sockaddr*)&ca, &len);
        if (fd < 0) break;
        std::thread([this, fd]{ handleClient(fd); }).detach();
    }
}

void WebSocketServer::handleClient(int client_fd) {
    char buf[4096] = {};
    int n = recv(client_fd, buf, sizeof(buf)-1, 0);
    if (n <= 0) { CLOSE_SOCKET(client_fd); return; }

    std::string resp = doHandshake(std::string(buf, n));
    send(client_fd, resp.c_str(), (int)resp.size(), 0);

    { std::lock_guard<std::mutex> lk(clients_mutex_); clients_.insert(client_fd); }

    char discard[64];
    while (recv(client_fd, discard, sizeof(discard), 0) > 0) {}

    { std::lock_guard<std::mutex> lk(clients_mutex_); clients_.erase(client_fd); }
    CLOSE_SOCKET(client_fd);
}

std::string WebSocketServer::doHandshake(const std::string& req) {
    auto kp = req.find("Sec-WebSocket-Key: ");
    if (kp == std::string::npos) return "";
    kp += 19;
    std::string key = req.substr(kp, req.find("\r\n", kp) - kp);
    std::string accept = sha1Base64(key + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11");
    return "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\n"
           "Connection: Upgrade\r\nSec-WebSocket-Accept: " + accept + "\r\n\r\n";
}

void WebSocketServer::broadcast(const std::string& message) {
    std::string frame = encodeFrame(message);
    std::lock_guard<std::mutex> lk(clients_mutex_);
    std::vector<int> dead;
    for (int fd : clients_) {
        if (send(fd, frame.c_str(), (int)frame.size(), 0) < 0) dead.push_back(fd);
    }
    for (int fd : dead) clients_.erase(fd);
}

std::string WebSocketServer::encodeFrame(const std::string& payload) {
    std::string frame;
    frame += '\x81';
    size_t len = payload.size();
    if (len < 126) {
        frame += (char)len;
    } else if (len < 65536) {
        frame += '\x7E';
        frame += (char)((len >> 8) & 0xFF);
        frame += (char)(len & 0xFF);
    }
    frame += payload;
    return frame;
}
