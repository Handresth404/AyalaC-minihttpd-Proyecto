#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "../include/http.h"

int parse_http_request(
    const char *request_buffer,
    HttpRequest *http_request)
{
    int parsed_values;

    parsed_values = sscanf(
        request_buffer,
        "%15s %255s %15s",
        http_request->method,
        http_request->path,
        http_request->version);

    // Inicializar headers vacios
    http_request->host[0] = '\0';
    http_request->user_agent[0] = '\0';
    http_request->connection[0] = '\0';
    // Buscar Host header
    char *host_header;
    host_header = strstr(
        request_buffer,
        "Host:");
    if (host_header != NULL)
    {
        sscanf(
            host_header,
            "Host: %255[^\r\n]",
            http_request->host);
    }

    // Buscar User-Agent header
    char *user_agent_header;
    user_agent_header = strstr(
        request_buffer,
        "User-Agent:");
    if (user_agent_header != NULL)
    {
        sscanf(
            user_agent_header,
            "User-Agent: %511[^\r\n]",
            http_request->user_agent);
    }

    // Buscar Connection header
    char *connection_header;
    connection_header = strstr(
        request_buffer,
        "Connection:");
    if (connection_header != NULL)
    {
        sscanf(
            connection_header,
            "Connection: %63[^\r\n]",
            http_request->connection);
    }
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
    const char *connection_type,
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
        "Connection: %s\r\n"
        "\r\n"
        "%s",

        status_code,
        content_type,
        body_length,
        connection_type,
        response_body);

    send(
        client_socket,
        response_buffer,
        response_length,
        0);
}

void send_400_response(int client_socket)
{
    send_http_response(
        client_socket,
        "400 Bad Request",
        "text/html",
        "close",
        "<h1>400 Bad Request</h1>");
}

void send_404_response(int client_socket)
{
    send_http_response(
        client_socket,
        "404 Not Found",
        "text/html",
        "close",
        "<h1>404 Not Found</h1>");
}

void send_403_response(int client_socket)
{
    send_http_response(
        client_socket,
        "403 Forbidden",
        "text/html",
        "close",
        "<h1>403 Forbidden</h1>");
}

void send_405_response(int client_socket)
{
    send_http_response(
        client_socket,
        "405 Method Not Allowed",
        "text/html",
        "close",
        "<h1>405 Method Not Allowed</h1>");
}

void send_500_response(int client_socket)
{
    send_http_response(
        client_socket,
        "500 Internal Server Error",
        "text/html",
        "close",
        "<h1>500 Internal Server Error</h1>");
}