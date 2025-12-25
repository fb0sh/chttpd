#include "chttpd.h"
#include <stdio.h>
#include <string.h>
#define PORT 4444
#define MAX_CONNECTIONS 100
#define BUFFER_SIZE 1024

int CHTTPD_DEBUG = 1;

HTTPResponse handler_hello(HTTPRequest *request)
{
    HTTPResponse response = {
        .version = HTTP_VERSION,
        .status_code = 200,
        .reason = "Ok",
        .body = "hello\n",
    };

    response.body_length = strlen(response.body);
    char lenbuf[32];
    snprintf(lenbuf, sizeof(lenbuf), "%zu", response.body_length);

    add_header(&response.headers, &response.header_count, "Content-Type", "text/plain");
    add_header(&response.headers, &response.header_count, "Content-Length", lenbuf);
    add_header(&response.headers, &response.header_count, "Connection", "close");

    return response;
}

int main(int argc, char *argv[])
{
    Route routes[] = {
        {"/hello", handler_hello}};

    HTTPServer server = {
        .port = PORT,
        .listen_fd = MAX_CONNECTIONS,
        .routes = routes,
        .route_count = sizeof(routes) / sizeof(routes[0])};

    start_http_server(&server);

    return 0;
}