#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "../include/http.h"

static int copy_header_value(
    const char *line_start,
    size_t line_length,
    const char *header_name,
    char *destination,
    size_t destination_size)
{
    size_t header_name_length;
    const char *value_start;
    size_t value_length;

    header_name_length = strlen(header_name);

    if (line_length < header_name_length ||
        strncmp(line_start, header_name, header_name_length) != 0)
    {
        return 0;
    }

    value_start = line_start + header_name_length;

    if (value_start < line_start + line_length && *value_start == ' ')
    {
        value_start++;
    }

    if (value_start > line_start + line_length)
    {
        return -1;
    }

    value_length = (line_start + line_length) - value_start;

    if (value_length == 0 || value_length >= destination_size)
    {
        return -1;
    }

    memcpy(destination, value_start, value_length);
    destination[value_length] = '\0';

    return 1;
}

int parse_http_request(
    const char *request_buffer,
    size_t request_length,
    HttpRequest *http_request)
{
    const char *request_end;
    const char *request_line_end;
    const char *method_end;
    const char *path_end;
    const char *version_end;
    const char *cursor;
    const char *line_end;
    size_t request_line_length;
    size_t method_length;
    size_t path_length;
    size_t version_length;
    size_t remaining_length;
    size_t header_line_length;
    int header_match;

    request_end = request_buffer + request_length;
    request_line_end = memchr(request_buffer, '\n', request_length);

    if (request_line_end == NULL ||
        request_line_end == request_buffer ||
        *(request_line_end - 1) != '\r')
    {
        return -1;
    }

    request_line_length = (size_t)(request_line_end - request_buffer - 1);

    method_end = memchr(request_buffer, ' ', request_line_length);

    if (method_end == NULL)
    {
        return -1;
    }

    path_end = memchr(method_end + 1, ' ',
        (size_t)(request_line_end - (method_end + 1) - 1));

    if (path_end == NULL || path_end >= request_line_end)
    {
        return -1;
    }

    method_length = (size_t)(method_end - request_buffer);
    path_length = (size_t)(path_end - (method_end + 1));
    version_end = request_line_end - 1;
    version_length = (size_t)(version_end - (path_end + 1));

    if (method_length == 0 ||
        method_length >= HTTP_METHOD_SIZE ||
        path_length == 0 ||
        path_length >= HTTP_PATH_SIZE ||
        version_length == 0 ||
        version_length >= HTTP_VERSION_SIZE)
    {
        return -1;
    }

    memcpy(http_request->method, request_buffer, method_length);
    http_request->method[method_length] = '\0';

    memcpy(http_request->path, method_end + 1, path_length);
    http_request->path[path_length] = '\0';

    memcpy(http_request->version, path_end + 1, version_length);
    http_request->version[version_length] = '\0';

    http_request->host[0] = '\0';
    http_request->user_agent[0] = '\0';
    http_request->connection[0] = '\0';

    cursor = request_line_end + 1;

    while (cursor < request_end)
    {
        remaining_length = (size_t)(request_end - cursor);
        line_end = memchr(cursor, '\n', remaining_length);

        if (line_end == NULL || line_end == cursor)
        {
            return -1;
        }

        if (*(line_end - 1) != '\r')
        {
            return -1;
        }

        header_line_length = (size_t)(line_end - cursor - 1);

        if (header_line_length == 0)
        {
            break;
        }

        header_match = copy_header_value(
            cursor,
            header_line_length,
            "Host:",
            http_request->host,
            sizeof(http_request->host));

        if (header_match < 0)
        {
            return -1;
        }

        header_match = copy_header_value(
            cursor,
            header_line_length,
            "User-Agent:",
            http_request->user_agent,
            sizeof(http_request->user_agent));

        if (header_match < 0)
        {
            return -1;
        }

        header_match = copy_header_value(
            cursor,
            header_line_length,
            "Connection:",
            http_request->connection,
            sizeof(http_request->connection));

        if (header_match < 0)
        {
            return -1;
        }

        cursor = line_end + 1;
    }

    return 0;
}

static int send_all(int client_socket, const void *buffer, int buffer_length)
{
    const char *current_buffer;
    int total_sent_bytes;

    current_buffer = (const char *)buffer;
    total_sent_bytes = 0;

    while (total_sent_bytes < buffer_length)
    {
        int sent_bytes;

        sent_bytes = send(
            client_socket,
            current_buffer + total_sent_bytes,
            buffer_length - total_sent_bytes,
            0);

        if (sent_bytes <= 0)
        {
            return -1;
        }

        total_sent_bytes += sent_bytes;
    }

    return 0;
}

void send_http_response(
    int client_socket,
    const char *status_code,
    const char *content_type,
    const char *connection_type,
    const void *response_body,
    int response_body_length
)
{
    char response_header[512];
    int response_length;

    response_length = snprintf(
        response_header,
        sizeof(response_header),

        "HTTP/1.1 %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %d\r\n"
        "Connection: %s\r\n"
        "\r\n",

        status_code,
        content_type,
        response_body_length,
        connection_type);

    if (response_length < 0)
    {
        return;
    }

    if (send_all(
        client_socket,
        response_header,
        response_length) < 0)
    {
        return;
    }

    send_all(
        client_socket,
        response_body,
        response_body_length);
}

void send_400_response(int client_socket)
{
    send_http_response(
        client_socket,
        "400 Bad Request",
        "text/html",
        "close",
        "<h1>400 Bad Request</h1>",
        (int)strlen("<h1>400 Bad Request</h1>"));
}

void send_404_response(int client_socket)
{
    send_http_response(
        client_socket,
        "404 Not Found",
        "text/html",
        "close",
        "<h1>404 Not Found</h1>",
        (int)strlen("<h1>404 Not Found</h1>"));
}

void send_403_response(int client_socket)
{
    send_http_response(
        client_socket,
        "403 Forbidden",
        "text/html",
        "close",
        "<h1>403 Forbidden</h1>",
        (int)strlen("<h1>403 Forbidden</h1>"));
}

void send_405_response(int client_socket)
{
    send_http_response(
        client_socket,
        "405 Method Not Allowed",
        "text/html",
        "close",
        "<h1>405 Method Not Allowed</h1>",
        (int)strlen("<h1>405 Method Not Allowed</h1>"));
}

void send_500_response(int client_socket)
{
    send_http_response(
        client_socket,
        "500 Internal Server Error",
        "text/html",
        "close",
        "<h1>500 Internal Server Error</h1>",
        (int)strlen("<h1>500 Internal Server Error</h1>"));
}