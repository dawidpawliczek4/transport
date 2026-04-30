// Dawid Pawliczek, 347081
#include "net.h"

#include <arpa/inet.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

int udp_socket_create(void) {
    return socket(AF_INET, SOCK_DGRAM, 0);
}

int udp_addr_init(struct sockaddr_in *addr, const char *ip, unsigned short port) {
    if (addr == NULL || ip == NULL) {
        return -1;
    }

    memset(addr, 0, sizeof(*addr));
    addr->sin_family = AF_INET;
    addr->sin_port = htons(port);

    if (inet_pton(AF_INET, ip, &addr->sin_addr) != 1) {
        return -1;
    }

    return 0;
}

ssize_t udp_send_data(int sockfd, const struct sockaddr_in *addr, const void *data, size_t len) {
    if (addr == NULL || data == NULL) {
        return -1;
    }

    return sendto(sockfd, data, len, 0, (const struct sockaddr *) addr, sizeof(*addr));
}

ssize_t udp_send_text(int sockfd, const struct sockaddr_in *addr, const char *text) {
    if (text == NULL) {
        return -1;
    }

    return udp_send_data(sockfd, addr, text, strlen(text));
}

ssize_t udp_recv_data_timeout(
    int sockfd,
    void *buffer,
    size_t buffer_size,
    struct sockaddr_in *sender,
    socklen_t *sender_len,
    int timeout_ms
) {
    struct pollfd poll_fd;
    int ready;
    ssize_t packet_len;

    if (buffer == NULL || timeout_ms < 0) {
        fprintf(stderr, "udp_recv_data_timeout failed: invalid argument\n");
        exit(1);
    }

    if ((sender == NULL) != (sender_len == NULL)) {
        fprintf(stderr, "udp_recv_data_timeout failed: invalid sender arguments\n");
        exit(1);
    }

    if (sender != NULL && sender_len != NULL) {
        *sender_len = sizeof(*sender);
    }

    poll_fd.fd = sockfd;
    poll_fd.events = POLLIN;
    poll_fd.revents = 0;

    ready = poll(&poll_fd, 1, timeout_ms);
    if (ready < 0) {
        perror("poll failed");
        exit(1);
    }

    if (ready == 0) {
        return 0;
    }

    packet_len = recvfrom(sockfd, buffer, buffer_size, 0, (struct sockaddr *) sender, sender_len);
    if (packet_len < 0) {
        perror("recvfrom failed");
        exit(1);
    }

    return packet_len;
}
