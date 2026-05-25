#include <string.h>

#include "../include/mime.h"

const char *get_mime_type(const char *file_path)
{
    const char *file_extension;

    file_extension = strrchr(file_path, '.');

    if (file_extension == NULL)
    {
        return "application/octet-stream";
    }

    // HTML
    if (strcmp(file_extension, ".html") == 0)
    {
        return "text/html";
    }

    /* CSS */
    if (strcmp(file_extension, ".css") == 0)
    {
        return "text/css";
    }

    // JavaScript
    if (strcmp(file_extension, ".js") == 0)
    {
        return "application/javascript";
    }

    // PNG
    if (strcmp(file_extension, ".png") == 0)
    {
        return "image/png";
    }

    // JPG y JPEG
    if (
        strcmp(file_extension, ".jpg") == 0 ||
        strcmp(file_extension, ".jpeg") == 0)
    {
        return "image/jpeg";
    }

    // TEXTO PLANO
    if (strcmp(file_extension, ".txt") == 0)
    {
        return "text/plain";
    }

    // TIPO DE ARCHIVO DESCONOCIDO
    return "application/octet-stream";
}