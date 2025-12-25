#include "chttpd.h"
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>

#define BUFFER_SIZE 4096
extern int CHTTPD_DEBUG;

int add_header(HTTPHeader **headers, size_t *headers_count, const char *name, const char *value)
{
    HTTPHeader header;

    // 创建新Header并赋值
    memset(&header, 0, sizeof(header));
    strncpy(header.name, name, sizeof(header.name) - 1);
    strncpy(header.value, value, sizeof(header.value) - 1);

    // 无论如何都会+1  可避免为空
    HTTPHeader *new_headers = realloc(*headers, (*headers_count + 1) * sizeof(HTTPHeader));
    if (!new_headers)
        return -1;

    *headers = new_headers;

    // 拷贝新 Header 到数组末尾
    (*headers)[*headers_count] = header;
    (*headers_count)++;

    return 0;
}
int add_route(HTTPServer **server_ptr, const char *path, RouteHandler handler)
{
    if (!server_ptr || !*server_ptr || !path || !handler)
        return -1;

    HTTPServer *server = *server_ptr;

    // 创建新 Route 并赋值
    Route route;
    memset(&route, 0, sizeof(route));
    strncpy(route.path, (char *)path, sizeof(route.path) - 1);
    route.handler = handler;

    // 重新分配 routes 数组
    Route *new_routes = realloc(server->routes, (server->route_count + 1) * sizeof(Route));
    if (!new_routes)
        return -1;

    server->routes = new_routes;

    // 拷贝到数组末尾
    server->routes[server->route_count] = route;
    server->route_count++;

    return 0;
}

HTTPRequest *parse_http_request(int client_fd)
{
    HTTPRequest *request = malloc(sizeof(HTTPRequest));
    if (!request)
        return NULL;

    request->fd = client_fd;
    request->headers = NULL;
    request->header_count = 0;
    request->body = NULL;
    request->body_length = 0;

    char buffer[BUFFER_SIZE];
    ssize_t n = recv(client_fd, buffer, sizeof(buffer) - 1, 0);
    if (n <= 0)
    {
        free(request);
        return NULL;
    }
    buffer[n] = '\0';

    // 解析请求行
    char method[16], path[256], version[16];
    char *line_end = strstr(buffer, "\r\n");
    if (!line_end || sscanf(buffer, "%15s %255s %15s", method, path, version) != 3)
    {
        free(request);
        return NULL;
    }
    strncpy(request->method, method, sizeof(request->method) - 1);
    request->method[sizeof(request->method) - 1] = '\0';

    strncpy(request->path, path, sizeof(request->path) - 1);
    request->path[sizeof(request->path) - 1] = '\0';

    strncpy(request->version, version, sizeof(request->version) - 1);
    request->version[sizeof(request->version) - 1] = '\0';

    // 解析 headers
    char *header_start = line_end + 2; // 跳过 \r\n
    char *headers_end = strstr(header_start, "\r\n\r\n");
    if (!headers_end)
        headers_end = buffer + n; // 没有空行就取结尾

    char *line = header_start;
    while (line < headers_end)
    {
        char *next = strstr(line, "\r\n");
        if (!next)
            next = headers_end;

        char header_name[128], header_value[512];
        if (sscanf(line, "%127[^:]: %511[^\r\n]", header_name, header_value) == 2)
        {
            add_header(&request->headers, &request->header_count, header_name, header_value);
        }

        line = next + 2;
    }

    // 解析 body 根据 Content-Length
    size_t content_length = 0;
    for (size_t i = 0; i < request->header_count; i++)
    {
        if (strcasecmp(request->headers[i].name, "Content-Length") == 0)
        {
            content_length = atoi(request->headers[i].value);
            break;
        }
    }

    if (content_length > 0)
    {
        request->body = malloc(content_length + 1);
        request->body_length = content_length;
        char *body_start = headers_end + 4; // 跳过 \r\n\r\n
        size_t body_read = buffer + n - body_start;
        if (body_read > content_length)
            body_read = content_length;
        memcpy(request->body, body_start, body_read);

        // 如果 body 没读完，继续读取
        size_t remain = content_length - body_read;
        char *p = request->body + body_read;
        while (remain > 0)
        {
            ssize_t r = recv(client_fd, p, remain, 0);
            if (r <= 0)
                break;
            remain -= r;
            p += r;
        }
        request->body[content_length] = '\0';
    }

    return request;
}

char *build_http_request(const HTTPRequest *request)
{
    size_t size = 0;
    char *buffer;
    char *p;

    // 计算请求行大小
    size += strlen(request->method) + 1; // add 1 space
    size += strlen(request->path) + 1;
    size += strlen(request->version) + 2; // \r\n

    for (size_t i = 0; i < request->header_count; i++)
    {
        size += strlen(request->headers[i].name) + 2;  // ": "
        size += strlen(request->headers[i].value) + 2; // "\r\n"
    }

    size += 2; // 空行 \r\n

    size += request->body_length;

    buffer = malloc(size + 1);
    if (!buffer)
        return NULL;

    p = buffer;

    // add request line
    p += sprintf(p, "%s %s %s\r\n", request->method, request->path, request->version);

    // add headers
    for (size_t i = 0; i < request->header_count; i++)
    {
        p += sprintf(p, "%s: %s\r\n", request->headers[i].name, request->headers[i].value);
    }

    //  Header / Body 分隔
    p += sprintf(p, "\r\n");

    // add body
    if (request->body && request->body_length > 0)
    {
        memcpy(p, request->body, request->body_length);
        p += request->body_length;
    }

    *p = '\0';
    return buffer;
}

char *build_http_response(const HTTPResponse *response)
{
    size_t size = 0;
    char *buffer;
    char *p;

    // count status line
    size += strlen(response->version) + 1; // add space
    size += 3;                             // status_code
    size += strlen(response->reason) + 2;

    //  count headers
    for (size_t i = 0; i < response->header_count; i++)
    {
        size += strlen(response->headers[i].name) + 2;
        size += strlen(response->headers[i].value) + 2;
    }

    size += 2; // 空行

    size += response->body_length;

    buffer = malloc(size + 1);
    if (!buffer)
        return NULL;

    p = buffer;

    // add status line
    p += sprintf(p, "%s %d %s\r\n", response->version, response->status_code, response->reason);

    // add headers
    for (size_t i = 0; i < response->header_count; i++)
    {
        p += sprintf(p, "%s: %s\r\n", response->headers[i].name, response->headers[i].value);
    }

    // Header / Body 分隔
    p += sprintf(p, "\r\n");

    //    add body
    if (response->body && response->body_length > 0)
    {
        memcpy(p, response->body, response->body_length);
        p += response->body_length;
    }

    *p = '\0';
    return buffer;
}

int destroy_http_request(HTTPRequest *request)
{
    free(request->headers);
    free(request->body);
    return close(request->fd);
}
static const char *http_get_header(const HTTPRequest *request, const char *name)
{
    if (!request || !request->headers)
        return NULL;

    for (size_t i = 0; i < request->header_count; i++)
    {
        if (strcasecmp(request->headers[i].name, name) == 0)
            return request->headers[i].value;
    }
    return NULL;
}
void log_http_request_access(const HTTPRequest *request)
{
    if (!request)
    {
        fprintf(stderr, "[INFO] <null request>\n");
        return;
    }

    /* time */
    char timebuf[32];
    time_t now = time(NULL);
    struct tm tm;

    localtime_r(&now, &tm);
    strftime(timebuf, sizeof(timebuf), "%Y/%m/%d %H:%M:%S", &tm);

    /* headers */
    const char *host = http_get_header(request, "Host");
    const char *ua = http_get_header(request, "User-Agent");

    fprintf(stderr,
            "[%s] fd=%d  %s %s %s  Host=%s  UA=\"%s\"  CL=%zu\n",
            timebuf,
            request->fd,
            request->method[0] ? request->method : "-",
            request->path[0] ? request->path : "-",
            request->version[0] ? request->version : "-",
            host ? host : "-",
            ua ? ua : "-",
            request->body_length);
}

// builtin-handler 404
HTTPResponse handler_notfound(HTTPRequest *request)
{
    HTTPResponse response = {
        .version = HTTP_VERSION,
        .status_code = 404,
        .reason = "Not Found",
        .body = "404 Not Found\n",
    };

    response.body_length = strlen(response.body);
    char lenbuf[32];
    snprintf(lenbuf, sizeof(lenbuf), "%zu", response.body_length);

    add_header(&response.headers, &response.header_count, "Content-Type", "text/plain");
    add_header(&response.headers, &response.header_count, "Content-Length", lenbuf);
    add_header(&response.headers, &response.header_count, "Connection", "close");

    return response;
}

int send_response(const HTTPRequest *request, const HTTPResponse response)
{
    // 生成 HTTP 原始报文
    char *data = build_http_response(&response);
    if (!data)
        return -1;

    // 计算长度
    size_t len = strlen(data);
    size_t sent = 0;

    // 循环发送，确保全部发出
    while (sent < len)
    {
        size_t n = send(request->fd, data + sent, len - sent, 0);
        if (n <= 0)
        {
            perror("send");
            free(data);
            return -1;
        }
        sent += n;
    }

    free(data);
    return 0;
}

// 分发并处理
int dispatch_route(HTTPServer *server, HTTPRequest *request)
{

    RouteHandler handler = handler_notfound; // 默认 404
    for (size_t i = 0; i < server->route_count; i++)
    {
        if (strcmp(server->routes[i].path, request->path) == 0)
        {
            handler = server->routes[i].handler;
            break;
        }
    }

    int status = send_response(request, handler(request));
    //
    if (CHTTPD_DEBUG)
    {
        log_http_request_access(request);
    }
    destroy_http_request(request);

    return status;
}
// 多线程分发处理
typedef struct
{
    HTTPServer *server;
    HTTPRequest *request;
} ThreadDispatchRouteArg;

void *thread_dispatch_route(void *thread_dispatch_route_arg)
{
    ThreadDispatchRouteArg *arg = (ThreadDispatchRouteArg *)thread_dispatch_route_arg;
    int status = dispatch_route(arg->server, arg->request);
    // check or log
    return NULL;
}

void start_http_server(HTTPServer *server)
{
    struct sockaddr_in addr;
    socklen_t addrlen = sizeof(addr);

    server->listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(server->listen_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(server->port);

    bind(server->listen_fd, (struct sockaddr *)&addr, sizeof(addr));
    listen(server->listen_fd, 5);

    printf("HTTP Server running on port %zu\n", server->port);

    while (1)
    {

        int client_fd = accept(server->listen_fd, (struct sockaddr *)&addr, &addrlen);
        if (client_fd < 0)
            continue;

        HTTPRequest *request = parse_http_request(client_fd);

        ThreadDispatchRouteArg *arg = malloc(sizeof(ThreadDispatchRouteArg));
        arg->server = server;
        arg->request = request;

        pthread_t thread_id;
        pthread_create(&thread_id, NULL, thread_dispatch_route, arg);
        pthread_detach(thread_id); // 线程结束自动释放资源
    }
}