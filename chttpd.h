#ifndef CHTTPD_H
#define CHTTPD_H
#include <stddef.h>
#define HTTP_VERSION "HTTP/1.1"
#define PATH_LEN 1024
// HTTPHeader
typedef struct
{
    char name[64];
    char value[256];
} HTTPHeader;

typedef struct
{
    // raw socket fd
    int fd;

    // request line
    char method[8];
    char path[PATH_LEN]; // URL 长度并没有硬性限制，服务器应能处理任意长度的 URI，若超出处理能力则返回 414 Request-URI Too Long 状态码。
    char version[16];
    // headers
    size_t header_count;
    HTTPHeader *headers;
    // body
    size_t body_length;
    char *body;
} HTTPRequest;

typedef struct
{
    // status line
    char version[16]; // HTTP/1.0 / HTTP/1.1
    int status_code;  // 200, 404, 500 ...
    char reason[64];  // OK, Not Found

    // headers
    size_t header_count;
    HTTPHeader *headers;

    // body
    size_t body_length;
    char *body;
} HTTPResponse;

// 路由
typedef HTTPResponse (*RouteHandler)(HTTPRequest *request); // 不使用const 以便middleware 扩展请求
// HTTPResponse route_handler(HTTPRequest *request);

typedef struct
{
    char path[PATH_LEN];
    RouteHandler handler;
} Route;

typedef struct
{
    size_t port;
    size_t listen_fd;
    size_t backlog; // listen 队列长度
    Route *routes;
    size_t route_count;
} HTTPServer;

// functions
int add_header(HTTPHeader **headers, size_t *headers_count, const char *name, const char *value);
int add_route(HTTPServer **server_ptr, const char *path, RouteHandler handler);

HTTPRequest *parse_http_request(int client_fd);
char *build_http_request(const HTTPRequest *request);
char *build_http_response(const HTTPResponse *response);
int destroy_http_request(HTTPRequest *request);

HTTPResponse handler_notfound(HTTPRequest *request);
int send_response(const HTTPRequest *request, const HTTPResponse response);

int dispatch_route(HTTPServer *server, HTTPRequest *request);

void start_http_server(HTTPServer *server);

#endif