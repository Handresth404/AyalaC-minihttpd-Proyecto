#include <stdio.h>
#include <string.h>

#include "../include/http.h"

int parse_http_request(
    const char *request_buffer,
    HttpRequest *http_request
)
{
    int parsed_values;

    parsed_values = sscanf(
        request_buffer,
        "%15s %255s %15s",
        http_request->method,
        http_request->path,
        http_request->version
    );

    if (parsed_values != 3)
    {
        return -1;
    }

    return 0;
}