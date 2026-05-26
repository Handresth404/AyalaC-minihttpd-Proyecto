#ifndef HTTP_H
#define HTTP_H

#include <stddef.h>

#define HTTP_METHOD_SIZE 16
#define HTTP_PATH_SIZE 256
#define HTTP_VERSION_SIZE 16

typedef struct
{
    char method[HTTP_METHOD_SIZE];
    char path[HTTP_PATH_SIZE];
    char version[HTTP_VERSION_SIZE];
    char host[256];
    char user_agent[512];
    char connection[64];
} HttpRequest;

int parse_http_request(
    const char *request_buffer,
    size_t request_length,
    HttpRequest *http_request);

void send_http_response(
    int client_socket,
    const char *status_code,
    const char *content_type,
    const char *connection_type,
    const void *response_body,
    int response_body_length);

void send_400_response(int client_socket);
void send_404_response(int client_socket);
void send_403_response(int client_socket);
void send_405_response(int client_socket);
void send_500_response(int client_socket);

#endif