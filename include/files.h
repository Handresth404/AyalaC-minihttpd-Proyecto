#ifndef FILES_H
#define FILES_H

#include "http.h"

//abriremos un archivo y leeremos el contenido en un buffer
int load_file_content(
    const char *file_path,
    char *file_buffer,
    int buffer_size
);

int serve_static_file_response(
    int client_socket,
    const HttpRequest *http_request,
    const char *www_root_path,
    const char *connection_type);

#endif