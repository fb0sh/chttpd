# CHTTPD - 多线程 HTTP 服务器（C 语言实现）

一个简单的多线程 HTTP 服务器，使用 C 语言实现。
支持动态路由、基本 HTTP 请求解析和响应生成。

---

## 功能特性

* 支持 HTTP/1.1 请求
* 使用 `pthread` 进行多线程请求处理
* 动态路由，支持自定义处理函数
* 支持 `GET` 请求（可扩展为 `POST`）
* 自定义响应头
* 基本的客户端请求日志记录

---

## 文件结构

```
.
├── Makefile          # 编译脚本
├── main.c            # 示例：定义路由并启动服务器
├── chttpd.c          # 核心服务器实现
├── chttpd.h          # 数据结构和函数声明
└── README.md         # 本文件
```

---

## 依赖要求

* GCC 或兼容 C 编译器
* POSIX 系统（Linux, macOS）
* `pthread` 库

---

## 编译

```bash
make
```

这将编译项目并生成可执行文件 `chttpd`。

清理生成文件：

```bash
make clean
```

---

## 使用方法

1. 在 `main.c` 中定义路由：

```c
HTTPResponse handler_hello(HTTPRequest *request) {
    HTTPResponse response = {
        .version = HTTP_VERSION,
        .status_code = 200,
        .reason = "OK",
        .body = "hello\n",
    };
    response.body_length = strlen(response.body);
    add_header(&response.headers, &response.header_count, "Content-Type", "text/plain");
    add_header(&response.headers, &response.header_count, "Content-Length", "6");
    return response;
}

int main() {
    Route routes[] = {
        {"/hello", handler_hello}
    };

    HTTPServer server = {
        .port = 4444,
        .routes = routes,
        .route_count = sizeof(routes)/sizeof(routes[0])
    };

    start_http_server(&server);
    return 0;
}
```

2. 运行服务器：

```bash
./chttpd
```

3. 使用 `curl` 测试：

```bash
curl http://localhost:4444/hello
```

预期输出：

```
hello
```

---

## API

### `int add_header(HTTPHeader **headers, size_t *headers_count, const char *name, const char *value)`

向 HTTP 请求或响应添加头部。

### `int add_route(HTTPServer **server_ptr, const char *path, RouteHandler handler)`

动态添加新的路由。

### `HTTPRequest *parse_http_request(int client_fd)`

解析来自客户端的原始 HTTP 请求。

### `char *build_http_response(const HTTPResponse *response)`

生成 HTTP 响应的原始报文。

### `int send_response(const HTTPRequest *request, const HTTPResponse response)`

向客户端发送 HTTP 响应。

### `int dispatch_route(HTTPServer *server, HTTPRequest *request)`

根据请求路径分发到对应的处理函数。

### `void start_http_server(HTTPServer *server)`

启动 HTTP 服务器并监听连接。每个请求将由单独线程处理。

---

## 日志记录

服务器将请求日志打印到 `stderr`：

```
[YYYY/MM/DD HH:MM:SS] fd=...  METHOD PATH VERSION  Host=...  UA="..."  CL=...
```

* `METHOD` - HTTP 方法（例如 GET）
* `PATH` - 请求路径
* `VERSION` - HTTP 版本
* `Host` - Host 头
* `UA` - User-Agent 头
* `CL` - 内容长度（Content-Length）

---