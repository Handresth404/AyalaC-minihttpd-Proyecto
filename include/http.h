#ifndef HTTP_H
#define HTTP_H

#define HTTP_METHOD_SIZE 16
#define HTTP_PATH_SIZE 256
#define HTTP_VERSION_SIZE 16

typedef struct
{
    char method[HTTP_METHOD_SIZE];
    char path[HTTP_PATH_SIZE];
    char version[HTTP_VERSION_SIZE];

} HttpRequest;

int parse_http_request(
    const char *request_buffer,
    HttpRequest *http_request
);

#endif