#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <unistd.h>
#include <string.h>
#include <fcntl.h>
#include <limits.h>

#include <sys/epoll.h>
#include <sys/socket.h>

#include "../include/server.h"
#include "../include/files.h"
#include "../include/http.h"
#include "../include/mime.h"

#define SERVER_PORT "8080"
#define MAX_EPOLL_EVENTS 64

static void close_client_connection(
    int epoll_file_descriptor,
    int client_socket)
{
    epoll_ctl(
        epoll_file_descriptor,
        EPOLL_CTL_DEL,
        client_socket,
        NULL);

    close(client_socket);
}

int main(void)
{
    int server_socket;
    int epoll_file_descriptor;

    struct epoll_event server_event;
    struct epoll_event triggered_events[MAX_EPOLL_EVENTS];

    printf("Iniciando MiniHTTPd...\n");

    // Crear socket servidor
    server_socket = create_server_socket(SERVER_PORT);

    if (server_socket < 0)
    {
        fprintf(stderr, "No se pudo crear el socket servidor\n");
        exit(EXIT_FAILURE);
    }

    printf("Servidor escuchando en puerto %s\n", SERVER_PORT);

    // Crear instancia de epoll
    epoll_file_descriptor = epoll_create1(0);

    if (epoll_file_descriptor < 0)
    {
        perror("epoll_create1");
        close(server_socket);
        exit(EXIT_FAILURE);
    }

    // Configurar evento para socket servidor
    server_event.events = EPOLLIN;
    server_event.data.fd = server_socket;

    // Registrar socket servidor en epoll
    if (
        epoll_ctl(
            epoll_file_descriptor,
            EPOLL_CTL_ADD,
            server_socket,
            &server_event) < 0)
    {
        perror("epoll_ctl");

        close(server_socket);
        close(epoll_file_descriptor);

        exit(EXIT_FAILURE);
    }

    printf("Event loop iniciado\n");

    char www_root_path[PATH_MAX];

    if (realpath("www", www_root_path) == NULL)
    {
        perror("realpath www");
        close(server_socket);
        close(epoll_file_descriptor);
        exit(EXIT_FAILURE);
    }

    // Bucle principal del servidor
    while (1)
    {
        int ready_file_descriptors;

        ready_file_descriptors = epoll_wait(
            epoll_file_descriptor,
            triggered_events,
            MAX_EPOLL_EVENTS,
            -1);

        if (ready_file_descriptors < 0)
        {
            perror("epoll_wait");
            break;
        }

        printf(
            "epoll detecto %d evento(s)\n",
            ready_file_descriptors);

        for (
            int current_event = 0;
            current_event < ready_file_descriptors;
            current_event++)
        {
            int triggered_file_descriptor;

            triggered_file_descriptor =
                triggered_events[current_event].data.fd;

            // Evento en socket servidor: nueva conexion
            if (triggered_file_descriptor == server_socket)
            {
                while (1)
                {
                    int client_socket;

                    client_socket = accept(
                        server_socket,
                        NULL,
                        NULL);

                    if (client_socket < 0)
                    {
                        if (errno == EAGAIN || errno == EWOULDBLOCK)
                        {
                            break;
                        }

                        perror("accept");
                        break;
                    }

                    int client_socket_flags;

                    client_socket_flags = fcntl(
                        client_socket,
                        F_GETFL,
                        0);

                    fcntl(
                        client_socket,
                        F_SETFL,
                        client_socket_flags | O_NONBLOCK);

                    struct epoll_event client_event;

                    client_event.events = EPOLLIN | EPOLLRDHUP;
                    client_event.data.fd = client_socket;

                    if (
                        epoll_ctl(
                            epoll_file_descriptor,
                            EPOLL_CTL_ADD,
                            client_socket,
                            &client_event) < 0)
                    {
                        perror("epoll_ctl client_socket");

                        close(client_socket);

                        continue;
                    }
                }
            }
            else
            {
                char request_buffer[4096];

                int received_bytes;

                if (triggered_events[current_event].events & (EPOLLHUP | EPOLLERR | EPOLLRDHUP))
                {
                    printf(
                        "Cliente desconectado en socket %d\n",
                        triggered_file_descriptor);

                    close_client_connection(
                        epoll_file_descriptor,
                        triggered_file_descriptor);

                    continue;
                }

                received_bytes = recv(
                    triggered_file_descriptor,
                    request_buffer,
                    sizeof(request_buffer) - 1,
                    0);

                // Cliente desconectado o error
                if (received_bytes <= 0)
                {
                    printf(
                        "Cliente desconectado en socket %d\n",
                        triggered_file_descriptor);

                    close_client_connection(
                        epoll_file_descriptor,
                        triggered_file_descriptor);

                    continue;
                }

                // Convertir a string segura
                request_buffer[received_bytes] = '\0';

                char *request_cursor;
                char *request_limit;

                request_cursor = request_buffer;
                request_limit = request_buffer + received_bytes;

                while (request_cursor < request_limit)
                {
                    HttpRequest http_request;
                    char *request_terminator;
                    size_t current_request_length;
                    const char *connection_type;
                    int should_close_connection;

                    request_terminator = strstr(request_cursor, "\r\n\r\n");

                    if (request_terminator == NULL)
                    {
                        printf("Solicitud HTTP incompleta o invalida\n");

                        send_400_response(triggered_file_descriptor);

                        close_client_connection(
                            epoll_file_descriptor,
                            triggered_file_descriptor);

                        break;
                    }

                    current_request_length =
                        (size_t)(request_terminator - request_cursor + 4);

                    if (
                        parse_http_request(
                            request_cursor,
                            current_request_length,
                            &http_request) < 0)
                    {
                        printf("Solicitud HTTP invalida\n");

                        send_400_response(triggered_file_descriptor);

                        close_client_connection(
                            epoll_file_descriptor,
                            triggered_file_descriptor);

                        break;
                    }

                    printf("Metodo HTTP : %s\n", http_request.method);

                    // Solo permitir metodo GET
                    if (strcmp(http_request.method, "GET") != 0)
                    {
                        printf(
                            "Metodo HTTP no permitido: %s\n",
                            http_request.method);

                        send_405_response(triggered_file_descriptor);

                        close_client_connection(
                            epoll_file_descriptor,
                            triggered_file_descriptor);

                        break;
                    }

                    // Bloquear directory traversal cuando ingrese ".." en la ruta
                    if (strstr(http_request.path, "..") != NULL)
                    {
                        printf("Intento de directory traversal bloqueado\n");

                        send_403_response(triggered_file_descriptor);

                        close_client_connection(
                            epoll_file_descriptor,
                            triggered_file_descriptor);

                        break;
                    }

                    if (
                        strcmp(
                            http_request.connection,
                            "close") == 0)
                    {
                        connection_type = "close";
                    }
                    else
                    {
                        if (strcmp(http_request.version, "HTTP/1.0") == 0)
                        {
                            connection_type = "close";
                        }
                        else
                        {
                            connection_type = "keep-alive";
                        }
                    }

                    printf("Version HTTP: %s\n", http_request.version);
                    printf("Host         : %s\n", http_request.host);
                    printf("User-Agent   : %s\n", http_request.user_agent);
                    printf("Connection   : %s\n", http_request.connection);

                    should_close_connection = 0;

                    should_close_connection = serve_static_file_response(
                        triggered_file_descriptor,
                        &http_request,
                        www_root_path,
                        connection_type);

                    if (should_close_connection)
                    {
                        close_client_connection(
                            epoll_file_descriptor,
                            triggered_file_descriptor);

                        break;
                    }

                    request_cursor = request_terminator + 4;
                }
            }
        }
    }

    close(server_socket);
    close(epoll_file_descriptor);

    return 0;
}