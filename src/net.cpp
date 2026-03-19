#include "net.h"

#include <iostream>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>

int e3_sock_connect(const char *addr, int addr_size)
{
    int conn = socket(AF_INET, SOCK_STREAM, 0);
    if (conn < 0) {
        std::cout << "Could not create socket" << std::endl;
        exit(1);
    }

    std::string addr_str(addr, addr_size);
    std::string ip = addr_str.substr(0, addr_str.find(':'));
    std::string port_str = addr_str.substr(addr_str.find(':') + 1);
    int port = std::stoi(port_str);

    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    inet_pton(AF_INET, ip.c_str(), &server_addr.sin_addr);

    if (connect(conn, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        std::cout << "Could not connect to server" << std::endl;
        exit(1);
    }

    int flag = 1;
    setsockopt(conn, IPPROTO_TCP, TCP_NODELAY, (char *)&flag, sizeof(int));

    return conn;
}

int e3_sock_write(int fd, const uint8_t *buf, size_t len)
{
    ssize_t n = write(fd, buf, len);
    return (int)n;
}

int e3_sock_read_exact(int fd, const uint8_t *buf, size_t len)
{
    size_t i = 0;
    for (;;) {
        ssize_t n = read(fd, (void*)&buf[i], len);
        if (n == 0) {
            //std::cout << "Connection closed" << std::endl;
            return -1;
        }
        if (n < 0) {
            //std::cout << "Read error" << std::endl;
            return -1;
        }
        i += n;
        len -= n;
        if (len == 0) {
            return 0;
        }
    }
    // unreachable
    return -1;
}

int e3_sock_bind(const char *addr, int addr_size)
{
    int listener = socket(AF_INET, SOCK_STREAM, 0);
    if (listener < 0) {
        std::cout << "Could not create socket" << std::endl;
        exit(1);
    }

    int flag = 1;
    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &flag, sizeof(int));

    std::string addr_str(addr, addr_size);
    std::string ip = addr_str.substr(0, addr_str.find(':'));
    std::string port_str = addr_str.substr(addr_str.find(':') + 1);
    int port = std::stoi(port_str);

    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    inet_pton(AF_INET, ip.c_str(), &server_addr.sin_addr);

    if (bind(listener, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("Could not bind to address");
        exit(1);
    }

    if (listen(listener, 5) < 0) {
        perror("Could not listen on socket");
        exit(1);
    }

    return listener;
}

int e3_sock_accept(int fd)
{
    struct sockaddr_in client_addr;
    socklen_t client_addr_len = sizeof(client_addr);
    int conn = accept(fd, (struct sockaddr *)&client_addr, &client_addr_len);
    if (conn < 0) {
        std::cout << "Could not accept connection" << std::endl;
        exit(1);
    }

    int flag = 1;
    setsockopt(conn, IPPROTO_TCP, TCP_NODELAY, (char *)&flag, sizeof(int));

    return conn;
}

void e3_sock_stream_close(int fd)
{
    close(fd);
}

void e3_sock_listener_close(int fd)
{
    close(fd);
}