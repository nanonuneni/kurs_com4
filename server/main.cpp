#include <sockpp/tcp_acceptor.h>
#include <iostream>
#include <fstream>
#include <cstdint>
#include <string>
#include <stdexcept>

constexpr uint32_t MAX_NAME_LEN = 255;
constexpr uint32_t MAX_FILE_SIZE = 50u * 1024 * 1024;

#ifdef _WIN32
#include <winsock2.h>
#pragma comment(lib, "ws2_32.lib")
#endif

sockpp::tcp_acceptor create_server() {
    sockpp::tcp_acceptor acc(12345);
    if (!acc) {
        throw std::runtime_error("Server creating error: " + acc.last_error_str());
    }
    std::cout << "Server online\n";
    return acc;
}

sockpp::tcp_socket connection(sockpp::tcp_acceptor& acc) {
    std::cout << "Waiting for connection...\n";
    sockpp::tcp_socket sock = acc.accept();
    if (!sock) {
        throw std::runtime_error("Connection error: " + acc.last_error_str());
    }
    std::cout << "Client online\n";
    return sock;
}

std::string receive_head(sockpp::tcp_socket& sock) {
    uint32_t name_length = 0;
    ssize_t name_length_received = sock.read_n(&name_length, sizeof(name_length));
    if (name_length_received != static_cast<ssize_t>(sizeof(name_length))) {
        throw std::runtime_error("Reading length of name error");
    }
    if (name_length == 0 || name_length > MAX_NAME_LEN) {
        throw std::runtime_error("Too big name");
    }
    std::string file_name(name_length, '\0');
    ssize_t file_name_received = sock.read_n(&file_name[0], name_length);
    if (file_name_received != static_cast<ssize_t>(name_length)) {
        throw std::runtime_error("Reading name error");
    }
    std::cout << "Name: " << file_name << "\n";
    return file_name;
}

void receive_body(sockpp::tcp_socket& sock, const std::string& file_name) {
    uint32_t file_size = 0;
    ssize_t file_size_received = sock.read_n(&file_size, sizeof(file_size));
    if (file_size_received != static_cast<ssize_t>(sizeof(file_size))) {
        throw std::runtime_error("Reading size error");
    }
    if (file_size == 0 || file_size > MAX_FILE_SIZE) {
        throw std::runtime_error("Too big size");
    }
    std::cout << "Size: " << file_size << " bytes\n";
    std::string save_path = "./" + file_name;
    std::ofstream output(save_path, std::ios::binary);
    if (!output.is_open()) {
        throw std::runtime_error("Creating file error");
    }

    char buf[4096];
    uint32_t received = 0;
    while (received < file_size) {
        size_t remaining = file_size - received;
        size_t to_receive = (sizeof(buf) < remaining) ? sizeof(buf) : remaining;
        ssize_t receive_bytes= sock.read(buf, to_receive);
        if (receive_bytes <= 0) {
            throw std::runtime_error("Lost connection");
        }
        output.write(buf, receive_bytes);
        received += static_cast<uint32_t>(receive_bytes);
    }
    output.close();
    std::cout << "File saved: " << file_name << "\n";
}

int main() {

#ifdef _WIN32
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
#endif

    try {
        sockpp::tcp_acceptor acc = create_server();
        while (true) {
            try {
                sockpp::tcp_socket sock = connection(acc);
                std::string file_name = receive_head(sock);
                receive_body(sock, file_name);
            } catch (const std::exception& e) {
                std::cerr << "Error: " << e.what() << "\n";
                continue;
            }
            std::cout << "1. Wait for another client\n";
            std::cout << "0. Server off\n";
            std::cout << "Your choice: ";
            std::string choice;
            std::getline(std::cin, choice);
            if (choice == "0") {
                std::cout << "Server offline\n";
                break;
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
