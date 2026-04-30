// Dawid Pawliczek, 347081
#include "window.h"
#include "net.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MIN(x, y) (((x) < (y)) ? (x) : (y))

static size_t window_index_for_start(uint64_t start) {
    /*
     * get index for ring buffer
     * example for WINDOW_SIZE = 4:
     * fragment 0 -> slot 0
     * fragment 1 -> slot 1
     * fragment 2 -> slot 2
     * fragment 3 -> slot 3
     * fragment 4 -> slot 0
     */
    return (size_t) ((start / CHUNK_SIZE) % WINDOW_SIZE);
}

static window_slot_t *slot_for_start(window_slot_t *window, uint64_t start) {
    return &window[window_index_for_start(start)];
}

int parse_packet(const unsigned char *recv_buf, ssize_t packet_len, data_packet_t *packet) {
    char header[64];
    uint64_t start;
    uint64_t length;
    char newline_char;
    int consumed = 0;

    if (recv_buf == NULL || packet == NULL || packet_len <= 0) {
        return -1;
    }

    const unsigned char *newline = memchr(recv_buf, '\n', (size_t) packet_len);
    if (newline == NULL) {
        return -1;
    }

    size_t header_len = (size_t) (newline - recv_buf) + 1U;
    if (header_len >= sizeof(header)) {
        return -1;
    }

    memcpy(header, recv_buf, header_len);
    header[header_len] = '\0';

    if (sscanf(header, "DATA %" SCNu64 " %" SCNu64 "%c%n", &start, &length, &newline_char, &consumed) != 3) {
        return -1;
    }

    if (newline_char != '\n' || consumed != (int) header_len || length == 0 || length > CHUNK_SIZE) {
        return -1;
    }

    if ((size_t) packet_len - header_len != length) {
        return -1;
    }

    packet->start = start;
    packet->length = length;
    packet->data = recv_buf + header_len;
    packet->data_len = (size_t) length;
    return 0;
}

static void prepare_slot(window_slot_t *slot, uint64_t start, uint64_t file_size) {
    slot->start = start;
    slot->length = MIN((uint64_t) CHUNK_SIZE, file_size - start);
    slot->last_sent_ms = 0;
    slot->active = true;
    slot->received = false;
}

static int send_request(int sockfd, const struct sockaddr_in *server_addr, window_slot_t *slot, uint64_t sent_at_ms) {
    char request[32];

    int len = snprintf(request, sizeof(request), "GET %" PRIu64 " %" PRIu64 "\n", slot->start, slot->length);
    if (len < 0 || (size_t) len >= sizeof(request)) {
        return -1;
    }

    if (udp_send_text(sockfd, server_addr, request) != len) {
        return -1;
    }

    slot->last_sent_ms = sent_at_ms;
    return 0;
}

void fill_window(window_slot_t *window, uint64_t window_start, uint64_t *window_end, uint64_t file_size) {

    // After receiving and flushing chunks from the beginning of the window,
    // window_start moves right. This function extends window_end to keep
    // the window filled with active slots.

    uint64_t new_end = window_start + (uint64_t) WINDOW_SIZE * CHUNK_SIZE;
    if (new_end > file_size) {
        new_end = file_size;
    }

    while (*window_end < new_end) {
        window_slot_t *slot = slot_for_start(window, *window_end);

        if (slot->active && slot->start != *window_end) {
            fprintf(stderr, "internal window state error\n");
            exit(1);
        }

        if (!slot->active) {
            prepare_slot(slot, *window_end, file_size);
        }

        *window_end += slot->length;
    }
}

void send_due_requests(
    int sockfd,
    const struct sockaddr_in *server_addr,
    window_slot_t *window,
    uint64_t window_start,
    uint64_t window_end,
    uint64_t current_ms
) {

    // Iterate through the window and send requests for chunks that:
    // 1. are active but not received yet,
    // 2. were never requested or timed out.

    for (uint64_t current = window_start; current < window_end; current += CHUNK_SIZE) {
        window_slot_t *slot = slot_for_start(window, current);

        if (slot->active && !slot->received && (slot->last_sent_ms == 0 || current_ms - slot->last_sent_ms >= REQUEST_TIMEOUT_MS)) {
                if (send_request(sockfd, server_addr, slot, current_ms) < 0) {
                    perror("send request failed in send_due_requests");
                    exit(1);
                }
        }
    }
}

int store_packet(window_slot_t *window, uint64_t window_start, uint64_t window_end, const data_packet_t *packet) {
    if (packet->start < window_start || packet->start >= window_end || packet->start % CHUNK_SIZE != 0) {
        return 0;
    }

    window_slot_t *slot = slot_for_start(window, packet->start);
    if (!slot->active || slot->start != packet->start || slot->length != packet->length) {
        return 0;
    }

    if (slot->received) {
        return 0;
    }

    memcpy(slot->data, packet->data, packet->data_len);
    slot->received = true;
    return 0;
}

void flush_ready_chunks_to_file(FILE *output_file, window_slot_t *window, uint64_t *window_start) {

    // Flush the continuous ready prefix from the start of the window,
    // then move window_start past the written chunks.

    while (true) {
        window_slot_t *slot = slot_for_start(window, *window_start);

        if (!slot->active || slot->start != *window_start || !slot->received) {
            break;
        }

        if (fwrite(slot->data, 1, (size_t) slot->length, output_file) != slot->length) {
            perror("fwrite failed");
            exit(1);
        }

        *window_start += slot->length;
        slot->active = false;
        slot->received = false;
        slot->last_sent_ms = 0;
    }
}
