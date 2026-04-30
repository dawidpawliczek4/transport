// Dawid Pawliczek, 347081
#include "helper.h"
#include "net.h"

#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#define MAX_FILE_SIZE 10000000ULL // defined in spec: "Wartość start powinna być liczbą całkowitą z zakresu [0, 10 000 000]"

void usage(const char *program_name) {
    fprintf(stderr, "Usage: %s <server_ip> <server_port> <file_name> <size>\n", program_name);
}

void require_argc(int argc, char *argv[], int expected_argc) {
    if (argc != expected_argc) {
        usage(argv[0]);
        exit(1);
    }
}

static void print_invalid_argument(const char *name, const char *text) {
    fprintf(stderr, "Invalid %s: %s\n", name, text == NULL ? "(null)" : text);
}

static int parse_u64(const char *name, const char *text, uint64_t max_value, uint64_t *value) {
    char *endptr;

    if (text == NULL || text[0] == '\0' || value == NULL) {
        print_invalid_argument(name, text);
        return -1;
    }

    for (const char *p = text; *p != '\0'; p++) {
        if (*p < '0' || *p > '9') {
            print_invalid_argument(name, text);
            return -1;
        }
    }

    errno = 0;
    unsigned long long parsed = strtoull(text, &endptr, 10);
    if (errno != 0 || endptr == text || *endptr != '\0' || parsed > max_value) {
        print_invalid_argument(name, text);
        return -1;
    }

    *value = parsed;
    return 0;
}

unsigned short require_port(const char *program_name, const char *text) {
    uint64_t value;
    if (parse_u64("port", text, 65535U, &value) < 0) {
        usage(program_name);
        exit(1);
    }

    if (value == 0) {
        print_invalid_argument("port", text);
        usage(program_name);
        exit(1);
    }

    return (unsigned short) value;
}

uint64_t require_file_size(const char *program_name, const char *text) {
    uint64_t file_size;
    if (parse_u64("size", text, MAX_FILE_SIZE, &file_size) < 0) {
        usage(program_name);
        exit(1);
    }

    return file_size;
}

void require_udp_addr(struct sockaddr_in *server_addr, const char *server_ip, unsigned short server_port) {
    if (udp_addr_init(server_addr, server_ip, server_port) < 0) {
        fprintf(stderr, "Invalid server IP address: %s\n", server_ip);
        exit(1);
    }
}

int require_udp_socket(void) {
    int sockfd = udp_socket_create();
    if (sockfd < 0) {
        perror("udp_socket_create failed");
        exit(1);
    }

    return sockfd;
}

FILE *require_output_file(const char *file_name) {
    FILE *output_file = fopen(file_name, "wb");
    if (output_file == NULL) {
        perror("fopen failed");
        exit(1);
    }

    return output_file;
}

void close_output_file(FILE *output_file) {
    if (fclose(output_file) != 0) {
        perror("fclose failed");
        exit(1);
    }
}

void close_udp_socket(int sockfd) {
    if (close(sockfd) < 0) {
        perror("close failed");
        exit(1);
    }
}

uint64_t now_ms(void) {
    struct timespec ts;

    if (clock_gettime(CLOCK_MONOTONIC, &ts) < 0) {
        perror("clock_gettime failed");
        exit(1);
    }

    return (uint64_t) ts.tv_sec * 1000U + (uint64_t) ts.tv_nsec / 1000000U;
}

bool same_sender(const struct sockaddr_in *a, const struct sockaddr_in *b) {
    return a->sin_addr.s_addr == b->sin_addr.s_addr && a->sin_port == b->sin_port;
}
