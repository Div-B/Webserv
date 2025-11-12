# Webserv
Webserv is a fully functional HTTP/1.1 server written in C++ from scratch.
It handles multiple clients concurrently, parses configuration files, and serves both static and dynamic content (via CGI), mimicking the core functionality of a simplified NGINX.

This project was initially completed as part of the 42 School curriculum to demonstrate knowledge of:

Network and socket programming

Event-driven I/O (select / poll)

HTTP protocol parsing

Configuration management and routing

CGI process handling

Features

-  Multi-client non-blocking I/O using select()

-  HTTP/1.1 support: GET, POST, and DELETE

-  Static file serving with MIME type detection

-  Autoindex directory listing

-  Custom error pages

-  CGI script execution (Python)

-  Config file parser with NGINX-like syntax

-  Graceful error handling for major HTTP codes
