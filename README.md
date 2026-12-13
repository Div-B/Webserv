
# Webserv

A lightweight HTTP/1.1 server written in C++20 using POSIX sockets and event-driven I/O.

Originally developed as a collaborative project at 42 Singapore, this repository represents my independent continuation of the original codebase beyond the curriculum's language constraints.

## Overview

Webserv implements fundamental web server functionality from scratch without relying on external HTTP server frameworks. The project explores network programming, HTTP protocol handling, process management, filesystem operations and concurrent client connections.

## Features

- HTTP/1.1 request parsing and response generation
- GET, POST and DELETE methods
- Concurrent client handling using `poll()`
- Non-blocking socket I/O
- HTTP keep-alive
- Static file serving and MIME type detection
- Configurable request routing
- File uploads and deletion
- Directory listing
- CGI execution using Python
- CGI timeout handling
- Custom error pages
- Configurable request body size limits
- NGINX-inspired configuration syntax

## Technical Stack

| Technology | Purpose |
|---|---|
| C++20 | Core implementation |
| POSIX sockets | Network communication |
| poll() | I/O multiplexing |
| fork(), execve() | CGI process execution |
| Unix pipes | Inter-process communication |
| Python | CGI scripts |
| Make | Build automation |
| curl | HTTP functional testing |

## Architecture

```text
HTTP Client
     |
     v
Server Event Loop (poll)
     |
     v
Connection Management
     |
     v
HTTP Request Parser
     |
     v
Request Router
     |
     +-- Static Files
     +-- Directory Listing
     +-- Upload / Delete
     +-- CGI Execution
     |
     v
HTTP Response
     |
     v
HTTP Client
```

## Project Structure

```text
Webserv/
├── main.cpp
├── server.cpp
├── server.hpp
├── connection.cpp
├── connection.hpp
├── HttpRequest.cpp
├── HttpRequest.hpp
├── HttpResponse.cpp
├── HttpResponse.hpp
├── Router.cpp
├── Router.hpp
├── configParser.cpp
├── configParser.hpp
├── config/
├── www/
├── TestingFiles/
├── Makefile
└── README.md
```

## Getting Started

### Prerequisites

- Unix-like operating system
- C++20-compatible compiler
- Make
- Python 3 for CGI scripts
- curl for command-line testing

### Build

```bash
git clone https://github.com/Div-B/Webserv.git
cd Webserv
make
```

### Run

```bash
./webserv config/test.conf
```

The example configuration listens on `127.0.0.1:8080`.

Open the following URL in a browser:

```text
http://127.0.0.1:8080/test.html
```

Alternatively, use curl:

```bash
curl -i http://127.0.0.1:8080/test.html
```

Press `Ctrl+C` to stop the server.

### Build Commands

| Command | Description |
|---|---|
| `make` | Build the executable |
| `make clean` | Remove object and dependency files |
| `make fclean` | Remove build artifacts and executable |
| `make re` | Rebuild the project |

## Functional Testing

The following functionality has been manually verified in a local macOS environment.

| Test | Expected result | Status |
|---|---|---|
| Clean compilation | Successful build | Pass |
| Server startup | Accepts connections | Pass |
| Static GET | 200 OK | Pass |
| Raw file upload | 201 Created | Pass |
| Uploaded file retrieval | 200 OK | Pass |
| File deletion | 204 No Content | Pass |
| Directory listing | HTML directory index | Pass |
| CGI GET | Dynamic response | Pass |
| CGI multipart POST | File uploaded | Pass |
| CGI timeout | Process termination and error response | Pass |
| Missing resource | 404 Not Found | Pass |
| Unsupported method | 405 Method Not Allowed | Pass |
| Oversized request | 413 | Pass |
| Concurrent requests | 100 requests with 10 concurrent clients | Pass |
| Graceful shutdown | Server terminates | Pass |

### Example Requests

Retrieve a static resource:

```bash
curl -i http://127.0.0.1:8080/test.html
```

Upload content:

```bash
curl -i \
  -H "Content-Type: text/plain" \
  --data "Webserv upload test" \
  http://127.0.0.1:8080/uploads/
```

Execute a CGI script:

```bash
curl -i "http://127.0.0.1:8080/cgi-bin/fileUpload.py?name=Test"
```

Basic concurrency smoke test:

```bash
seq 1 100 | xargs -P 10 -I {} \
  curl --max-time 10 -s -o /dev/null -w '%{http_code}\n' \
  http://127.0.0.1:8080/test.html | sort | uniq -c
```

## Limitations

This project is intended for educational purposes rather than production deployment.

Potential areas for future improvement include:

- Stricter HTTP request validation.
- Filesystem path containment and security hardening.
- RAII-based resource management.
- Automated regression testing.
- More comprehensive performance testing.

## Learning Outcomes

- Network programming and TCP socket communication.
- Event-driven server architecture.
- HTTP request and response processing.
- Unix process management and inter-process communication.
- Filesystem operations and resource management.
- Systematic functional testing and debugging.