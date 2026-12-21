#include <sockpp/tcp_connector.h>
#include <iostream>
#include <string>
#include <filesystem>
#include <cstdint>
#include <fstream>
#include <vector>
#include <stdexcept>

constexpr uint32_t MAX_NAME_LEN = 255;
constexpr uint32_t MAX_FILE_SIZE = 50u * 1024 * 1024;

#ifdef _WIN32
#include <winsock2.h>
#pragma comment(lib, "ws2_32.lib")
#endif


sockpp::tcp_connector connection() {
    std::cout << "Enter server IP: ";
    std::string ip_server;
    std::getline(std::cin, ip_server);
    if (ip_server.empty()) {
        throw std::runtime_error("Empty IP");
    }
    sockpp::tcp_connector conn;
    if (!conn.connect(sockpp::inet_address(ip_server, 12345))) {
        throw std::runtime_error("Fail connection to " + ip_server);
    }
    std::cout << "Successful connection\n";
    return conn;
}

std::filesystem::path send_head(sockpp::tcp_connector& conn) {
    std::cout << "Write path to the file: ";
    std::string file_path;
    std::getline(std::cin, file_path);
    if (file_path.empty()) {
        throw std::runtime_error("Empty path");
    }
    std::filesystem::path path(file_path);
    std::string file_name = path.filename().string();
    std::cout << "Filename: " << file_name << "\n";
    if (!std::filesystem::exists(path)) {
        throw std::runtime_error("File dont exist");
    }
    uint32_t name_length = static_cast<uint32_t>(file_name.length());
    if (name_length > MAX_NAME_LEN) {
        throw std::runtime_error("Too big name");
    }
    conn.write_n(&name_length, sizeof(name_length));
    conn.write_n(&file_name[0], file_name.length());
    return path;
}

void send_body(sockpp::tcp_connector& conn, const std::filesystem::path& path) {
    std::ifstream image(path, std::ios::binary);
    if (!image.is_open()) {
        throw std::runtime_error("Image dont open");
    }
    uint32_t file_size = static_cast<uint32_t>(std::filesystem::file_size(path));
    if (file_size > MAX_FILE_SIZE) {
        throw std::runtime_error("Too big file");
    }   
    conn.write_n(&file_size, sizeof(file_size));
    std::cout << "Size: " << file_size << "\n";
    
    char buf[4096];
    uint32_t sent = 0;
    while (sent < file_size) {
        size_t remaining = file_size - sent;
        size_t to_send = (sizeof(buf) < remaining) ? sizeof(buf) : remaining;
        image.read(buf, to_send);
        std::streamsize read_bytes = image.gcount();
        if (read_bytes <= 0) {
            throw std::runtime_error("Reading error");
        }
        conn.write_n(buf, read_bytes);
        sent += static_cast<uint32_t>(read_bytes);
    }
    std::cout << "File successfully send\n";
}

int main() {

#ifdef _WIN32
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
#endif

    try {
        sockpp::tcp_connector conn = connection();
        std::filesystem::path path = send_head(conn);
        send_body(conn, path);

        std::cout << "Disconnecting\n";
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
