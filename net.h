// Dawid Pawliczek, 347081
#ifndef NET_H
#define NET_H

#include <netinet/in.h>
#include <stddef.h>
#include <sys/socket.h>
#include <sys/types.h>

int udp_socket_create(void);
int udp_addr_init(struct sockaddr_in *addr, const char *ip, unsigned short port);
ssize_t udp_send_data(int sockfd, const struct sockaddr_in *addr, const void *data, size_t len);
ssize_t udp_send_text(int sockfd, const struct sockaddr_in *addr, const char *text);
ssize_t udp_recv_data_timeout(
    int sockfd,
    void *buffer,
    size_t buffer_size,
    struct sockaddr_in *sender,
    socklen_t *sender_len,
    int timeout_ms
);

#endif
