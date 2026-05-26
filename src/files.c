#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <limits.h>

#include "../include/files.h"
#include "../include/http.h"
#include "../include/mime.h"

int serve_static_file_response(
    int client_socket,
    const HttpRequest *http_request,
    const char *www_root_path,
    const char *connection_type)
{
    char requested_file_path[512];
    char resolved_file_path[PATH_MAX];
    char file_content_buffer[131072];
    int file_content_length;
    const char *content_type;

    if (strcmp(http_request->path, "/") == 0)
    {
        snprintf(
            requested_file_path,
            sizeof(requested_file_path),
            "www/index.html");
    }
    else
    {
        snprintf(
            requested_file_path,
            sizeof(requested_file_path),
            "www%s",
            http_request->path);
    }

    printf(
        "Archivo solicitado: %s\n",
        requested_file_path);

    if (realpath(requested_file_path, resolved_file_path) == NULL)
    {
        if (errno == EACCES || errno == EPERM)
        {
            send_403_response(client_socket);
        }
        else if (errno == ENOENT || errno == ENOTDIR)
        {
            send_404_response(client_socket);
        }
        else
        {
            send_500_response(client_socket);
        }

        return 1;
    }

    if (
        strncmp(
            resolved_file_path,
            www_root_path,
            strlen(www_root_path)) != 0 ||
        (
            resolved_file_path[strlen(www_root_path)] != '\0' &&
            resolved_file_path[strlen(www_root_path)] != '/'))
    {
        send_403_response(client_socket);
        return 1;
    }

    content_type = get_mime_type(resolved_file_path);

    file_content_length = load_file_content(
        resolved_file_path,
        file_content_buffer,
        sizeof(file_content_buffer));

    if (file_content_length < 0)
    {
        if (errno == EACCES || errno == EPERM)
        {
            send_403_response(client_socket);
        }
        else if (errno == ENOENT || errno == ENOTDIR)
        {
            send_404_response(client_socket);
        }
        else
        {
            send_500_response(client_socket);
        }

        return 1;
    }

    send_http_response(
        client_socket,
        "200 OK",
        content_type,
        connection_type,
        file_content_buffer,
        file_content_length);

    return strcmp(connection_type, "close") == 0;
}

int load_file_content(
    const char *file_path,
    char *file_buffer,
    int buffer_size
)
{
    int file_descriptor;
    int total_bytes_read;

    file_descriptor = open(file_path, O_RDONLY);

    if (file_descriptor < 0)
    {
        return -1;
    }

    total_bytes_read = read(
        file_descriptor,
        file_buffer,
        buffer_size - 1
    );

    close(file_descriptor);

    if (total_bytes_read < 0)
    {
        return -1;
    }

    file_buffer[total_bytes_read] = '\0';

    return total_bytes_read;
}