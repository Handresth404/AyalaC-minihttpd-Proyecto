#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>

#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>

#include "../include/server.h"

#define MAX_PENDING_CONNECTIONS 64

int create_server_socket(const char *port)
{
    struct addrinfo address_hints;
    struct addrinfo *address_result;
    struct addrinfo *current_address;

    int server_socket;
    int socket_option;
    int socket_flags;
    int address_status;

    /*
     * Permitir reutilizacion rapida del puerto
     */
    socket_option = 1;

    /*
     * Inicializar estructura hints
     */
    memset(&address_hints, 0, sizeof(address_hints));

    /*
     * IPv4 o IPv6
     */
    address_hints.ai_family = AF_UNSPEC;

    /*
     * Socket TCP
     */
    address_hints.ai_socktype = SOCK_STREAM;

    /*
     * Socket servidor
     */
    address_hints.ai_flags = AI_PASSIVE;

    /*
     * Obtener direcciones disponibles
     */
    address_status = getaddrinfo(
        NULL,
        port,
        &address_hints,
        &address_result
    );

    if (address_status != 0)
    {
        fprintf(
            stderr,
            "getaddrinfo: %s\n",
            gai_strerror(address_status)
        );

        return -1;
    }

    /*
     * Probar direcciones hasta lograr bind()
     */
    for (
        current_address = address_result;
        current_address != NULL;
        current_address = current_address->ai_next
    )
    {
        /*
         * Crear socket
         */
        server_socket = socket(
            current_address->ai_family,
            current_address->ai_socktype,
            current_address->ai_protocol
        );

        if (server_socket < 0)
        {
            continue;
        }

        /*
         * Evitar "Address already in use"
         */
        setsockopt(
            server_socket,
            SOL_SOCKET,
            SO_REUSEADDR,
            &socket_option,
            sizeof(socket_option)
        );

        /*
         * Asociar socket al puerto
         */
        if (
            bind(
                server_socket,
                current_address->ai_addr,
                current_address->ai_addrlen
            ) == 0
        )
        {
            break;
        }

        close(server_socket);
    }

    freeaddrinfo(address_result);

    /*
     * Ninguna direccion funciono
     */
    if (current_address == NULL)
    {
        fprintf(stderr, "No se pudo hacer bind()\n");
        return -1;
    }

    /*
     * Habilitar modo escucha
     */
    if (
        listen(
            server_socket,
            MAX_PENDING_CONNECTIONS
        ) < 0
    )
    {
        perror("listen");

        close(server_socket);

        return -1;
    }

    /*
     * Obtener flags actuales
     */
    socket_flags = fcntl(server_socket, F_GETFL, 0);

    if (socket_flags < 0)
    {
        perror("fcntl F_GETFL");

        close(server_socket);

        return -1;
    }

    /*
     * Activar modo no bloqueante
     */
    if (
        fcntl(
            server_socket,
            F_SETFL,
            socket_flags | O_NONBLOCK
        ) < 0
    )
    {
        perror("fcntl F_SETFL");

        close(server_socket);

        return -1;
    }

    return server_socket;
}