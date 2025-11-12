#ifndef ROUTER_HPP
#define ROUTER_HPP

#include <dirent.h>
#include <fcntl.h>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>
#include <ctime>
#include "HttpRequest.hpp"
#include "HttpResponse.hpp"
#include "configParser.hpp"
#include "connection.hpp"

struct connectionInfo;
class Router
{
public:
	static HttpResponse *route(const HttpRequest &req, const serverConfig &cfg, connectionInfo &connec);
};

// Utils
bool is_validMethod(const LocationConfig &loc, const std::string &method);
const LocationConfig *matchLocation(const std::string &path, const std::vector<LocationConfig> &locs);
std::string getFullPath(const std::string &reqPath, const LocationConfig &loc);
std::string getUploadPath(const std::string &reqPath, const LocationConfig &loc);
std::string getMimeType(const std::string &path);
std::string readFile(const std::string &path);
std::string generateDirectoryList(const std::string &fullPath, const std::string reqPath);
bool isCGIRequest(const std::string &path, const LocationConfig &loc);
bool fileExists(const std::string &path);
bool isDirectory(const std::string &path);

// Serve static file/directory
HttpResponse *handleFileRequest(const std::string &fullPath, const serverConfig &config);
HttpResponse *handleDirectoryRequest(const std::string &fullPath, const std::string &reqPath, const LocationConfig &loc, const serverConfig &config);
HttpResponse *handleFileUpload(const HttpRequest &req, const LocationConfig &loc, const serverConfig &cfg);
HttpResponse *handleDeleteRequest(const HttpRequest &req, const LocationConfig &loc, const serverConfig &cfg);

// CGI
HttpResponse *handleCGI(const HttpRequest &req, const LocationConfig &loc, const serverConfig &cfg, const std::string &cleanedPath, connectionInfo &connec);
void parseCGI_Output(const std::string &output, HttpResponse *response);
std::vector<std::string> createCGI_ENV(const HttpRequest &req, const LocationConfig &loc, const serverConfig &cfg);

// Redirection
HttpResponse *handleRedirect(const LocationConfig &loc);

// Errors
void serveErrorPage(int code, const serverConfig &config, HttpResponse *response);
std::string generateErrorPage(int code, const std::string &message);

#endif
