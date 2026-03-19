#ifndef NET_H
#define NET_H

#include <cstdlib>
#include <cstdint>

extern "C" {
int e3_sock_connect(const char *addr, int addr_size);
int e3_sock_write(int fd, const uint8_t *buf, size_t len);
int e3_sock_read_exact(int fd, const uint8_t *buf, size_t len);
int e3_sock_bind(const char *addr, int addr_size);
int e3_sock_accept(int fd);
void e3_sock_stream_close(int fd);
void e3_sock_listener_close(int fd);
}

#endif