#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "../include/http.h"

int parse_http_request(
    const char *request_buffer,
    HttpRequest *http_request
)
{
    int parsed_values;

    parsed_values = sscanf(
        request_buffer,
        "%15s %255s %15s",
        http_request->method,
        http_request->path,
        http_request->version
    );

    if (parsed_values != 3)
    {
        return -1;
    }

    return 0;
}

void send_http_response(
    int client_socket,
    const char *status_code,
    const char *content_type,
    const char *response_body
)
{
    char response_buffer[4096];

    int body_length;
    int response_length;

    body_length = strlen(response_body);

    response_length = snprintf(
        response_buffer,
        sizeof(response_buffer),

        "HTTP/1.1 %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %d\r\n"
        "Connection: close\r\n"
        "\r\n"
        "%s",

        status_code,
        content_type,
        body_length,
        response_body
    );

    send(
        client_socket,
        response_buffer,
        response_length,
        0
    );
}

void send_404_response(int client_socket)
{
    send_http_response(
        client_socket,
        "404 Not Found",
        "text/html",
        "<h1>404 Not Found</h1>"
    );
}

void send_405_response(int client_socket)
{
    send_http_response(
        client_socket,
        "405 Method Not Allowed",
        "text/html",
        "<h1>405 Method Not Allowed</h1>"
    );
}