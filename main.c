// Dawid Pawliczek, 347081
#include "helper.h"
#include "net.h"
#include "window.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <unistd.h>

#define POLL_GRANULARITY_MS 100 // arbitrarily chosen
#define MAX_DATA_HEADER_SIZE 64 // size of header of response

int main(int argc, char *argv[]) {

    require_argc(argc, argv, 5);
    unsigned short server_port = require_port(argv[0], argv[2]);
    uint64_t file_size = require_file_size(argv[0], argv[4]);

    struct sockaddr_in server_addr;
    require_udp_addr(&server_addr, argv[1], server_port);

    int sockfd = require_udp_socket();
    FILE *output_file = require_output_file(argv[3]);

    // window is range: [window_start, window_end)
    window_slot_t window[WINDOW_SIZE] = {0};
    uint64_t window_start = 0;
    uint64_t window_end = 0;

    while (window_start < file_size) {
        unsigned char recv_buf[MAX_DATA_HEADER_SIZE + CHUNK_SIZE];
        struct sockaddr_in sender_addr;
        socklen_t sender_len = sizeof(sender_addr);

        fill_window(window, window_start, &window_end, file_size);

        uint64_t current_ms = now_ms();
        send_due_requests(sockfd, &server_addr, window, window_start, window_end, current_ms);

        ssize_t packet_len = udp_recv_data_timeout(sockfd, recv_buf, sizeof(recv_buf), &sender_addr, &sender_len,
                                                   POLL_GRANULARITY_MS);

        if (packet_len > 0 && same_sender(&sender_addr, &server_addr)) {
            data_packet_t packet;

            if (parse_packet(recv_buf, packet_len, &packet) == 0) {
                store_packet(window, window_start, window_end, &packet);
            }
        }

        flush_ready_chunks_to_file(output_file, window, &window_start);
    }

    close_output_file(output_file);
    close_udp_socket(sockfd);

    return 0;
}
