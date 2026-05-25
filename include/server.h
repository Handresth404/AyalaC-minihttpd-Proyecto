#ifndef SERVER_H
#define SERVER_H

#define MAX_EVENTS 64
#define REQUEST_BUFFER_SIZE 4096

int create_server_socket(const char *port);

#endif