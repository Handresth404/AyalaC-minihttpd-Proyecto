#ifndef FILES_H
#define FILES_H

//abriremos un archivo y leeremos el contenido en un buffer
int load_file_content(
    const char *file_path,
    char *file_buffer,
    int buffer_size
);

#endif