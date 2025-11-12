#pragma once
#include <string>
#include <string_view>
#include <vector>
#include <map>
#include <utility>
#include <cstddef>

struct LocationConfig {
    std::string                 path;                  
    std::string                 root;
    std::string                 index;
    std::string                 upload_path;
    std::string                 cgi_extension;
    std::string                 redirect;
    std::vector<std::string>    methods;
    bool                        autoindex{false};
    std::size_t                 client_max_body_size{0};
    bool                        cgi_enabled{false};
};

struct serverConfig {
    std::vector<std::pair<std::string,int>> listen_address;
    std::vector<std::string>                server_name;
    std::string                             root;
    std::string                             index;
    std::map<int,std::string>               error_pages;
    std::vector<LocationConfig>             locations;
    std::size_t                             client_max_body_size{1024};
};

class ConfigParser {
public:
    explicit ConfigParser(const std::string& configfile_path);

    std::vector<serverConfig> parse();
    const std::vector<std::string>& getTokens() const;
    void printTokens() const;

private:
    void tokenize();
    std::string next_Token();
    bool Tokens_remaining();
    void expected_Token(const std::string& expected);

    bool validIP(const std::string& ip);
    bool validPort(int port);
    void parseMaxSize(const std::string& str, std::size_t& size);
    void parseListen(const std::string& str, std::string& ip, int& port);
    LocationConfig parseLocationBlock();
    serverConfig   parseServerBlock();

private:
    std::string              configfile_path;
    std::vector<std::string> tokens;
    std::size_t              pos{0};
};
