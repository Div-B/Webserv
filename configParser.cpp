#include "configParser.hpp"

#include <cctype>
#include <cstdlib>
#include <stdexcept>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <string_view>

static inline bool is_space(char c) {
    return std::isspace(static_cast<unsigned char>(c)) != 0;
}

static inline void rtrim_inplace(std::string& s) {
    while (!s.empty() && is_space(s.back())) s.pop_back();
}

ConfigParser::ConfigParser(const std::string& path)
: configfile_path(path), pos(0) {}

void ConfigParser::tokenize()
{
    std::ifstream file(configfile_path);
    if (!file.is_open())
        throw std::runtime_error("Cannot open configuration file " + configfile_path);

    std::string line;
    while (std::getline(file, line))
    {
        // strip comments
        if (auto hash = line.find('#'); hash != std::string::npos)
            line.erase(hash);

        rtrim_inplace(line);
        if (line.empty()) continue;

        // tokenize: { } ; and whitespace separations
        for (std::size_t i = 0; i < line.size(); ++i)
        {
            if (is_space(line[i])) continue;

            if (line[i] == '{' || line[i] == '}' || line[i] == ';') {
                tokens.emplace_back(1, line[i]);
                continue;
            }

            std::string tmp;
            while (i < line.size()
                   && !is_space(line[i])
                   && line[i] != '{' && line[i] != '}' && line[i] != ';')
            {
                tmp += line[i++];
            }
            --i;
            if (!tmp.empty()) tokens.emplace_back(std::move(tmp));
        }
    }
}

const std::vector<std::string>& ConfigParser::getTokens() const { return tokens; }

void ConfigParser::printTokens() const
{
    std::cout << "Tokens:\n";
    for (std::size_t i = 0; i < tokens.size(); ++i)
        std::cout << "[" << i << "] \"" << tokens[i] << "\"\n";
}

std::string ConfigParser::next_Token()
{
    if (pos >= tokens.size())
        throw std::runtime_error("Unexpected end-of-tokens");
    return tokens[pos++];
}

bool ConfigParser::Tokens_remaining() { return pos < tokens.size(); }

void ConfigParser::expected_Token(const std::string& expected)
{
    if (pos >= tokens.size())
        throw std::runtime_error("Expected token: " + expected + " but reached end");

    if (tokens[pos] != expected)
        throw std::runtime_error("Token mismatch: expected '" + expected + "', got '" + tokens[pos] + "'");
    ++pos;
}

std::vector<serverConfig> ConfigParser::parse()
{
    tokenize();
    std::vector<serverConfig> servers;
    while (Tokens_remaining())
    {
        std::string token = next_Token();
        if (token == "server")
        {
            expected_Token("{");
            serverConfig server = parseServerBlock();
            servers.emplace_back(std::move(server));
        }
        else {
            throw std::runtime_error("Unexpected token at top-level: " + token);
        }
    }
    return servers;
}

bool ConfigParser::validIP(const std::string& ip)
{
    std::istringstream iss(ip);
    std::string segment;
    int count = 0;

    while (std::getline(iss, segment, '.'))
    {
        ++count;
        if (segment.empty() || segment.size() > 3) return false;
        for (char ch : segment)
            if (!std::isdigit(static_cast<unsigned char>(ch))) return false;

        int num = std::stoi(segment);
        if (num < 0 || num > 255) return false;
    }
    return count == 4;
}

bool ConfigParser::validPort(int port)
{
    return (port > 0 && port <= 65535);
}

void ConfigParser::parseMaxSize(const std::string& str, std::size_t& size)
{
    if (str.empty())
        throw std::runtime_error("Empty size string");

    std::size_t idx = 0;
    unsigned long long val = 0;

    try {
        val = std::stoull(str, &idx);
    } catch (...) {
        throw std::runtime_error("Invalid size string: " + str);
    }

    char suffix = (idx < str.size()) ? str[idx] : '\0';
    switch (suffix) {
        case '\0': break;
        case 'K': val *= 1024ull; break;
        case 'M': val *= 1024ull * 1024ull; break;
        case 'G': val *= 1024ull * 1024ull * 1024ull; break;
        default:
            throw std::runtime_error("Invalid size suffix: " + std::string(1, suffix));
    }
    size = static_cast<std::size_t>(val);
}

void ConfigParser::parseListen(const std::string& s, std::string& ip, int& port)
{
    if (auto colon = s.find(':'); colon == std::string::npos) {
        ip = "127.0.0.1";
        port = std::stoi(s);
    } else {
        ip   = s.substr(0, colon);
        port = std::stoi(s.substr(colon + 1));
    }

    if (!validIP(ip))
        throw std::runtime_error("Invalid IP address: " + ip);
    if (!validPort(port))
        throw std::runtime_error("Invalid port: " + std::to_string(port));
}

LocationConfig ConfigParser::parseLocationBlock()
{
    LocationConfig loc;

    while (Tokens_remaining())
    {
        std::string token = next_Token();

        if (token == "}") break;

        if (token == "root") {
            loc.root = next_Token();
            expected_Token(";");
        }
        else if (token == "methods") {
            while (Tokens_remaining()) {
                std::string method = next_Token();
                if (method == ";") break;
                loc.methods.emplace_back(std::move(method));
            }
        }
        else if (token == "index") {
            loc.index = next_Token();
            expected_Token(";");
        }
        else if (token == "autoindex") {
            std::string val = next_Token();
            loc.autoindex = (val == "on");
            expected_Token(";");
        }
        else if (token == "upload_path") {
            loc.upload_path = next_Token();
            expected_Token(";");
        }
        else if (token == "cgi_extension") {
            loc.cgi_extension = next_Token();
            expected_Token(";");
        }
        else if (token == "client_max_body_size") {
            std::string size_str = next_Token();
            parseMaxSize(size_str, loc.client_max_body_size);
            expected_Token(";");
        }
        else if (token == "redirect") {
            loc.redirect = next_Token();
            expected_Token(";");
        }
        else if (token == "cgi_enabled") {
            std::string val = next_Token();
            loc.cgi_enabled = (val == "on");
            expected_Token(";");
        }
        else {
            throw std::runtime_error("Unknown directive in location block: " + token);
        }
    }
    return loc;
}

serverConfig ConfigParser::parseServerBlock()
{
    serverConfig server;

    while (Tokens_remaining())
    {
        std::string token = next_Token();

        if (token == "}") break;

        if (token == "listen") {
            std::string listen_value = next_Token();
            std::string host; int port;
            parseListen(listen_value, host, port);
            server.listen_address.emplace_back(std::move(host), port);
            expected_Token(";");
        }
        else if (token == "server_name") {
            while (Tokens_remaining()) {
                std::string name = next_Token();
                if (name == ";") break;
                server.server_name.emplace_back(std::move(name));
            }
        }
        else if (token == "root") {
            server.root = next_Token();
            expected_Token(";");
        }
        else if (token == "index") {
            server.index = next_Token();
            expected_Token(";");
        }
        else if (token == "error_page") {
            std::string code = next_Token();
            std::string path = next_Token();
            int status = std::stoi(code);
            server.error_pages[status] = std::move(path);
            expected_Token(";");
        }
        else if (token == "location") {
            std::string path = next_Token();
            expected_Token("{");
            LocationConfig location = parseLocationBlock();
            location.path = std::move(path);

            for (const auto& it : server.locations)
                if (it.path == location.path)
                    throw std::runtime_error("Duplicate location block for path: " + location.path);

            if (location.root.empty()) {
                std::string parent = server.root;
                if (parent.size() > 1 && parent.back() == '/') parent.pop_back();
                location.root = parent + location.path;
            }
            if (location.index.empty()) location.index = server.index;
            if (location.client_max_body_size == 0) location.client_max_body_size = server.client_max_body_size;

            if (location.path == "/cgi-bin") {
                parseMaxSize("5M", location.client_max_body_size);
                std::cout << "Maximum file size allowed is set to 5M for cgi-bin. Any value set manually will be overwritten\n";
            }
            server.locations.emplace_back(std::move(location));
        }
        else if (token == "client_max_body_size") {
            std::string size_str = next_Token();
            parseMaxSize(size_str, server.client_max_body_size);
            expected_Token(";");
        }
        else {
            throw std::runtime_error("Unknown member in server block: " + token);
        }
    }

    if (server.root.empty())
        throw std::runtime_error("Missing 'root' directive in server block");

    return server;
}
