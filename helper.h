// Dawid Pawliczek, 347081
#ifndef HELPER_H
#define HELPER_H

#include <netinet/in.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

void usage(const char *program_name);
void require_argc(int argc, char *argv[], int expected_argc);
unsigned short require_port(const char *program_name, const char *text);
uint64_t require_file_size(const char *program_name, const char *text);
void require_udp_addr(struct sockaddr_in *server_addr, const char *server_ip, unsigned short server_port);
int require_udp_socket(void);
FILE *require_output_file(const char *file_name);
void close_output_file(FILE *output_file);
void close_udp_socket(int sockfd);
uint64_t now_ms(void);
bool same_sender(const struct sockaddr_in *a, const struct sockaddr_in *b);

#endif
