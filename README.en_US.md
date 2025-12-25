# CHTTPD - Multi-threaded HTTP Server in C

A simple, multi-threaded HTTP server written in C.
Supports dynamic routes, basic HTTP request parsing, and response generation.

---

## Features

* Handles HTTP/1.1 requests
* Multi-threaded request processing using `pthread`
* Dynamic routing with custom handlers
* Supports `GET` requests (extendable to `POST`)
* Custom response headers
* Basic logging of client requests

---

## File Structure

```
.
├── Makefile          # Build script
├── main.c            # Example usage: define routes and start server
├── chttpd.c          # Core server implementation
├── chttpd.h          # Data structures and function declarations
└── README.md         # This file
```

---

## Requirements

* GCC or compatible C compiler
* POSIX-compliant system (Linux, macOS)
* `pthread` library

---

## Build

```bash
make
```

This will compile the project and generate the executable `chttpd`.

To clean build artifacts:

```bash
make clean
```

---

## Usage

1. Define routes in `main.c`:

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

2. Run the server:

```bash
./chttpd
```

3. Test with `curl`:

```bash
curl http://localhost:4444/hello
```

Expected output:

```
hello
```

---

## API

### `int add_header(HTTPHeader **headers, size_t *headers_count, const char *name, const char *value)`

Add a header to an HTTP request or response.

### `int add_route(HTTPServer **server_ptr, const char *path, RouteHandler handler)`

Add a new route to the server dynamically.

### `HTTPRequest *parse_http_request(int client_fd)`

Parse a raw HTTP request from a client socket.

### `char *build_http_response(const HTTPResponse *response)`

Build raw HTTP response data from `HTTPResponse`.

### `int send_response(const HTTPRequest *request, const HTTPResponse response)`

Send an HTTP response to a client.

### `int dispatch_route(HTTPServer *server, HTTPRequest *request)`

Dispatch a request to the corresponding route handler.

### `void start_http_server(HTTPServer *server)`

Start the HTTP server and listen for incoming connections. Each request is handled in a separate thread.

---

## Logging

Server logs requests to `stderr`:

```
[YYYY/MM/DD HH:MM:SS] fd=...  METHOD PATH VERSION  Host=...  UA="..."  CL=...
```

* `METHOD` - HTTP method (e.g., GET)
* `PATH` - Request path
* `VERSION` - HTTP version
* `Host` - Host header
* `UA` - User-Agent header
* `CL` - Content-Length

---