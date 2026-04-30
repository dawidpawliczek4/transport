// Dawid Pawliczek, 347081
#ifndef WINDOW_H
#define WINDOW_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <netinet/in.h>

#define CHUNK_SIZE 1000U // defined in spec: "długość z zakresu [1, 1 000]."
#define WINDOW_SIZE 1500U // arbitrarily chosen
#define REQUEST_TIMEOUT_MS 500U // arbitrarily chosen

typedef struct {
    uint64_t start;
    uint64_t length;
    uint64_t last_sent_ms;
    bool active;
    bool received;
    unsigned char data[CHUNK_SIZE];
} window_slot_t;

typedef struct {
    uint64_t start;
    uint64_t length;
    const unsigned char *data;
    size_t data_len;
} data_packet_t;

int parse_packet(const unsigned char *recv_buf, ssize_t packet_len, data_packet_t *packet);
void fill_window(window_slot_t *window, uint64_t window_start, uint64_t *window_end, uint64_t file_size);

void send_due_requests(
    int sockfd,
    const struct sockaddr_in *server_addr,
    window_slot_t *window,
    uint64_t window_start,
    uint64_t window_end,
    uint64_t current_ms
);

int store_packet(window_slot_t *window, uint64_t window_start, uint64_t window_end, const data_packet_t *packet);
void flush_ready_chunks_to_file(FILE *output_file, window_slot_t *window, uint64_t *window_start);

#endif
