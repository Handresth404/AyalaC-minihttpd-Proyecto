#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>

#include "../include/files.h"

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