#include "Router.hpp"
HttpResponse *Router::route(const HttpRequest &req, const serverConfig &cfg, connectionInfo &connec)
{
	size_t q;
	std::string raw;
	std::string fullPath;
	std::string path;
	HttpResponse *response;
	const LocationConfig *loc;
	std::string scriptName;
	std::string pathInfo;

	response = new HttpResponse();

	raw = req.getPath();
	q = raw.find('?');
	if (q == std::string::npos)
		path = raw;
	else
		path = raw.substr(0, q);
	std::cout << path << std::endl;
	loc = matchLocation(path, cfg.locations);
	if (!loc)
	{
		response->setStatus(404);
		serveErrorPage(404, cfg, response);
		return (response);
	}
	if (isCGIRequest(path, *loc))
	{
		size_t dot = path.rfind(loc->cgi_extension);
		size_t end = dot + loc->cgi_extension.size();
		scriptName = path.substr(0, end);
		pathInfo = path.substr(end);
	}
	else
	{
		scriptName = path;
		pathInfo = "";
	}
	if (!loc->redirect.empty())
	{
		delete response;
		return (handleRedirect(*loc));
	}
	if (!is_validMethod(*loc, req.getMethod()))
	{
		std::string allowed = "";
		response->setStatus(405);
		for(size_t i = 0; i <loc->methods.size(); ++i)
		{
			allowed = allowed + " " + loc->methods[i];
		}
		response->setHeader("ALLOWED_METHODS=",allowed);
		serveErrorPage(405, cfg, response);
		return (response);
	}
	if (req.getBody().size() > loc->client_max_body_size)
	{
		response->setStatus(413);
		serveErrorPage(413, cfg, response);
		return (response);
	}
	fullPath = getFullPath(scriptName, *loc);
	if ((req.getMethod() == "GET" || req.getMethod() == "POST") && isCGIRequest(scriptName, *loc))
	{
		delete response;
		return (handleCGI(req, *loc, cfg, scriptName, connec));
	}
	if (req.getMethod() == "POST")
	{
		if (!loc->upload_path.empty())
		{
			delete response;
			return (handleFileUpload(req, *loc, cfg));
		}
		else
		{
			response->setStatus(403);
			serveErrorPage(403, cfg, response);
			return (response);
		}
	}
	if (req.getMethod() == "DELETE")
	{
		delete response;
		return (handleDeleteRequest(req, *loc, cfg));
	}
	if (isDirectory(fullPath))
	{
		delete response;
		return (handleDirectoryRequest(fullPath, scriptName, *loc, cfg));
	}
	if (fileExists(fullPath))
	{
		delete response;
		return (handleFileRequest(fullPath, cfg));
	}
	response->setStatus(404);
	serveErrorPage(404, cfg, response);
	return (response);
}
HttpResponse *handleRedirect(const LocationConfig &loc)
{
	HttpResponse *response;
	std::ostringstream body;

	response = new HttpResponse();
	response->setStatus(301);
	response->setHeader("Content-Type", "text/html");
	response->setHeader("Location", loc.redirect);

	body << "301 :" << response->getStatusMsg(301) << "\n";
	body << "Redirecting to " << loc.redirect;
	response->setBody(body.str());
	response->setContentLength();

	return (response);
}

HttpResponse *handleDeleteRequest(const HttpRequest &req, const LocationConfig &loc, const serverConfig &cfg)
{
	HttpResponse *response;
	std::string fullPath;

	response = new HttpResponse();

	fullPath = getFullPath(req.getPath(), loc);

	if (!fileExists(fullPath))
	{
		response->setStatus(404);
		serveErrorPage(404, cfg, response);
		return (response);
	}

	if (std::remove(fullPath.c_str()) != 0)
	{
		response->setStatus(403);
		serveErrorPage(403, cfg, response);
		return (response);
	}
	response->setStatus(204);
	response->setHeader("Content-Type", getMimeType(fullPath));
	return (response);
}

std::string generateDirectoryList(const std::string &fullPath, const std::string reqPath)
{
	DIR *directory;
	struct dirent *entry;
	std::ostringstream html;

	directory = opendir(fullPath.c_str());
	if (!directory)
		return ("");

	html << "<html><head><title>" << reqPath << " :Index </title></head><body>";
	html << "<ul>";
	while ((entry = readdir(directory)) != NULL)
	{
		html << "<li><a href =\"" << reqPath;
		if (reqPath.empty() || reqPath[reqPath.length() - 1] != '/')
			html << "/";
		html << entry->d_name << "\">" << entry->d_name << "</a></li>";
	}
	html << "</ul></body></html>";
	closedir(directory);
	return (html.str());
}

void serveErrorPage(int code, const serverConfig &config, HttpResponse *response)
{
	std::string content;
	std::string createErrorPage;
	std::string errorPagePath;
	std::map<int, std::string>::const_iterator it;

	it = config.error_pages.find(code);
	if (it != config.error_pages.end())
	{
		errorPagePath = config.root + it->second;
		if (fileExists(errorPagePath))
		{
			content = readFile(errorPagePath);
			if (!content.empty())
			{
				response->setHeader("Content-Type", "text/html");
				response->setBody(content);
				response->setContentLength();
				return;
			}
		}
	}
	createErrorPage = generateErrorPage(code, response->getStatusMsg(code));
	response->setHeader("Content-Type", "text/html");
	response->setBody(createErrorPage);
}

std::string getFullPath(const std::string &reqPath, const LocationConfig &loc)
{
	std::string rel;
	std::string base;

	rel = reqPath.substr(loc.path.size());
	if (!rel.empty() && rel[0] == '/')
		rel.erase(0, 1);

	base = loc.root;

	if (base.size() > 1 && base[base.size() - 1] == '/')
		base.erase(base.size() - 1, 1);

	return (rel.empty() ? base : (base + "/" + rel));
}

HttpResponse *handleDirectoryRequest(const std::string &fullPath, const std::string &reqPath, const LocationConfig &loc, const serverConfig &config)
{
	std::string content;
	std::string indexFile;
	std::string indexPath;
	HttpResponse *response;

	response = new HttpResponse();
	indexFile = loc.index;
	if (indexFile.empty())
		indexFile = "index.html";

	indexPath = fullPath + "/" + indexFile;
	if (fileExists(indexPath))
	{
		content = readFile(indexPath);
		if (content.empty())
		{
			response->setStatus(500);
			serveErrorPage(500, config, response);
			return (response);
		}
		response->setStatus(200);
		response->setHeader("Content-Type", "text/html");
		response->setBody(content);
		response->setContentLength();
		return (response);
	}
	if (loc.autoindex)
	{
		content = generateDirectoryList(fullPath, reqPath);
		if (content == "")
		{
			serveErrorPage(403, config, response);
			return (response);
		}
		response->setStatus(200);
		response->setHeader("Content-Type", "text/html");
		response->setBody(content);
		return (response);
	}
	response->setStatus(403);
	serveErrorPage(403, config, response);
	return (response);
}

HttpResponse *handleFileRequest(const std::string &fullPath, const serverConfig &config)
{
	std::string content;
	HttpResponse *response;

	response = new HttpResponse();
	content = readFile(fullPath);
	if (content.empty())
	{
		response->setStatus(500);
		serveErrorPage(500, config, response);
		return (response);
	}
	response->setStatus(200);
	response->setHeader("Content-Type", getMimeType(fullPath));
	response->setBody(content);
	response->setContentLength();
	return (response);
}

bool is_validMethod(const LocationConfig &loc, const std::string &method)
{
	size_t i;

	i = 0;
	while (i < loc.methods.size())
	{
		if (loc.methods[i] == method)
			return (true);
		i++;
	}
	return (false);
}

const LocationConfig *matchLocation(const std::string &path, const std::vector<LocationConfig> &locs)
{
	size_t i;
	size_t maxMatched;
	std::string locPath;
	const LocationConfig *match;

	i = 0;
	maxMatched = 0;
	match = NULL;

	while (i < locs.size())
	{
		locPath = locs[i].path;
		if (path.compare(0, locPath.size(), locPath) == 0)
		{
			if (locPath == "/")
			{
				if (locPath.size() > maxMatched)
				{
					match = &locs[i];
					maxMatched = locPath.size();
				}
			}
			else
			{
				if (path.size() == locPath.size() || (path.size() > locPath.size() && path[locPath.size()] == '/'))
				{
					if (locPath.size() > maxMatched)
					{
						match = &locs[i];
						maxMatched = locPath.size();
					}
				}
			}
		}
		i++;
	}
	return (match);
}

bool fileExists(const std::string &path)
{
	std::ifstream f(path.c_str());
	return (f.is_open());
}

bool isDirectory(const std::string &path)
{
	struct stat s;
	if (stat(path.c_str(), &s) != 0)
		return (false);
	return (S_ISDIR(s.st_mode));
}

std::string readFile(const std::string &path)
{
	std::ifstream file(path.c_str());
	std::ostringstream ss;

	if (!file)
	{
		std::cerr << "readfile error:: Failed to open file " << path << std::endl;
		return ("");
	}
	ss << file.rdbuf();
	if (file.fail())
	{
		std::cerr << "readfile error:: Failed while reading file " << path << std::endl;
		return ("");
	}
	return (ss.str());
}

HttpResponse *handleRawBody(const HttpRequest &req, const LocationConfig &loc, const serverConfig &cfg)
{
	std::string body;
	std::string uploadDir;
	struct stat st;
	HttpResponse *response = new HttpResponse();

	uploadDir = loc.upload_path;
	if (!uploadDir.empty() && uploadDir[uploadDir.length() - 1] != '/')
		uploadDir += "/";
	if (stat(uploadDir.c_str(), &st) != 0)
	{
		if (mkdir(uploadDir.c_str(), 0755) != 0)
		{
			response->setStatus(500);
			serveErrorPage(500, cfg, response);
			return (response);
		}
	}
	else if (!S_ISDIR(st.st_mode))
	{
		response->setStatus(500);
		serveErrorPage(500, cfg, response);
		return (response);
	}

	body = req.getBody();
	std::stringstream ss;
	ss << uploadDir << "upload_" << std::time(NULL) << ".txt";
	std::string fullPath = ss.str();

	std::ofstream out(fullPath.c_str(), std::ios::binary);
	if (!out)
	{
		response->setStatus(500);
		serveErrorPage(500, cfg, response);
		return response;
	}
	out.write(body.data(), body.size());
	out.close();

	std::string html = "<html><body> uploaded successfully at " + fullPath + "</body></html>";
	response->setStatus(201);
	response->setHeader("Content-Type", "text/html");
	response->setBody(html);
	return response;
}

HttpResponse *handleFileUpload(const HttpRequest &req, const LocationConfig &loc, const serverConfig &cfg)
{
	int fileCount;
	int collisionCount;
	int status;
	size_t i;
	size_t pos;
	size_t boundaryPos;
	size_t nextPartPos;
	size_t headerEnd;
	size_t dispoPos;
	size_t end;
	size_t dot;
	std::string body;
	std::string contentType;
	std::string boundary;
	std::string currentPart;
	std::string headers;
	std::string fileContent;
	std::string filename;
	std::string fullPath;
	std::string path;
	std::string uploadDir;
	std::stringstream ss;
	std::stringstream html;
	std::ofstream out;
	struct stat st;
	HttpResponse *response;

	response = new HttpResponse();
	body = req.getBody();

	if (body.empty())
	{
		response->setStatus(400);
		serveErrorPage(400, cfg, response);
		return (response);
	}

	if (loc.upload_path.empty())
	{
		response->setStatus(403);
		serveErrorPage(403, cfg, response);
		return (response);
	}

	if (body.size() > loc.client_max_body_size)
	{
		response->setStatus(413);
		serveErrorPage(413, cfg, response);
		return (response);
	}

	contentType = req.getHeader("Content-Type");

	if (contentType.find("multipart/form-data") == std::string::npos)
	{
		return (handleRawBody(req, loc, cfg));
	}
	boundaryPos = contentType.find("boundary=");

	if (boundaryPos == std::string::npos)
	{
		response->setStatus(400);
		serveErrorPage(400, cfg, response);
		return (response);
	}
	boundary = "--" + contentType.substr(boundaryPos + 9);

	uploadDir = loc.upload_path;
	if (!uploadDir.empty() && uploadDir[uploadDir.length() - 1] != '/')
		uploadDir += "/";
	if (stat(uploadDir.c_str(), &st) != 0)
	{
		if (mkdir(uploadDir.c_str(), 0755) != 0)
		{
			response->setStatus(500);
			serveErrorPage(500, cfg, response);
			return (response);
		}
	}
	else if (!S_ISDIR(st.st_mode))
	{
		response->setStatus(500);
		serveErrorPage(500, cfg, response);
		return (response);
	}

	pos = body.find(boundary);
	if (pos == std::string::npos)
	{
		response->setStatus(400);
		serveErrorPage(400, cfg, response);
		return (response);
	}
	pos += boundary.length() + 2;
	fileCount = 0;

	while (true)
	{
		nextPartPos = body.find(boundary, pos);
		if (nextPartPos == std::string::npos)
			break;

		currentPart = body.substr(pos, nextPartPos - pos);
		headerEnd = currentPart.find("\r\n\r\n");

		if (headerEnd == std::string::npos)
		{
			pos = nextPartPos + boundary.length();
			continue;
		}

		headers = currentPart.substr(0, headerEnd);
		fileContent = currentPart.substr(headerEnd + 4);

		if (fileContent.size() >= 2 && fileContent[fileContent.size() - 2] == '\r' && fileContent[fileContent.size() - 1] == '\n')
			fileContent.resize(fileContent.size() - 2);

		if (headers.find("Content-Disposition: form-data;") == std::string::npos)
		{
			pos = nextPartPos + boundary.length();
			continue;
		}

		if (fileContent.empty() || fileContent.size() > 5 * 1024 * 1024)
		{
			pos = nextPartPos + boundary.length();
			continue;
		}
		ss << "upload_" << std::time(NULL);
		filename = ss.str();
		dispoPos = headers.find("filename=\"");
		if (dispoPos != std::string::npos)
		{
			dispoPos += 10;
			end = headers.find("\"", dispoPos);
			if (end != std::string::npos)
				filename = headers.substr(dispoPos, end - dispoPos);
		}

		i = 0;
		while (i < filename.size())
		{
			if (!std::isalnum(filename[i]) && filename[i] != '.' && filename[i] != '_' && filename[i] != '-')
				filename[i] = '_';
			i++;
		}

		dot = filename.rfind('.');
		std::string base = filename;
		std::string ext = "";

		if (dot != std::string::npos)
		{
			base = filename.substr(0, dot);
			ext = filename.substr(dot);
		}

		fullPath = uploadDir + filename;
		status = stat(fullPath.c_str(), &st);
		collisionCount = 1;

		while (status == 0)
		{
			std::stringstream ss;
			ss << uploadDir << base << "_" << collisionCount << ext;
			fullPath = ss.str();
			status = stat(fullPath.c_str(), &st);
			collisionCount++;
		}

		out.open(fullPath.c_str(), std::ios::binary);
		if (out.is_open())
		{
			out.write(fileContent.c_str(), fileContent.size());
			out.close();
			html << "<p>Saved: " << filename << "</p>\n";
			fileCount++;
		}

		pos = nextPartPos + boundary.length();
		if (body.substr(pos, 2) == "--")
			break;
		pos += 2;
	}

	if (fileCount == 0)
	{
		response->setStatus(400);
		serveErrorPage(400, cfg, response);
		return (response);
	}

	html << "<html><body>" << fileCount << " file(s) uploaded.</body></html>";
	response->setStatus(201);
	response->setHeader("Content-Type", "text/html");
	response->setBody(html.str());
	response->setContentLength();
	return (response);
}

bool isCGIRequest(const std::string &path, const LocationConfig &loc)
{
	size_t dot;
	size_t end;

	dot = path.rfind('.');
	if (!loc.cgi_enabled || loc.cgi_extension.empty() || dot == std::string::npos)
		return (false);
	end = dot + loc.cgi_extension.size();
	if (end == path.size() || path[end] == '/')
		return true;

	return false;
}
std::string to_string(int a)
{
	std::ostringstream ss;
	ss << a;
	return ss.str();
}
std::vector<std::string> createCGI_ENV(const HttpRequest &req, const LocationConfig &loc, const serverConfig &cfg)
{
	std::vector<std::string> env;
	std::string rawPath = req.getPath();
	size_t q = rawPath.find('?');
	std::string path;
	std::string query_str;
	std::string scriptPath;

	if (q == std::string::npos)
	{
		path = rawPath;
		query_str = "";
	}
	else
	{
		path = rawPath.substr(0, q);
		query_str = rawPath.substr(q + 1);
	}
	std::string ScriptName = path;
	std::string pathInfo = "";
	size_t dot = path.rfind(loc.cgi_extension);
	if (dot != std::string::npos)
	{
		size_t end = dot + loc.cgi_extension.size();
		ScriptName = path.substr(0, end);
		pathInfo = path.substr(end);
	}
	scriptPath = getFullPath(path, loc);

	env.push_back("GATEWAY_INTERFACE=CGI/1.1");
	env.push_back("REQUEST_METHOD=" + req.getMethod());
	env.push_back("SERVER_NAME=" + cfg.listen_address[0].first);
	env.push_back("SERVER_PORT=" + to_string(cfg.listen_address[0].second));
	env.push_back("QUERY_STRING=" + query_str);
	env.push_back("CONTENT_TYPE=" + req.getHeader("CONTENT-TYPE"));
	env.push_back("CONTENT_LENGTH=" + req.getHeader("CONTENT-LENGTH"));
	env.push_back("SCRIPT_NAME=" + ScriptName);
	env.push_back("SCRIPT_FILENAME=" + scriptPath);
	env.push_back("PATH_INFO=" + pathInfo);
	env.push_back("UPLOAD_PATH=" + loc.upload_path);
	return env;
}

HttpResponse *handleCGI(const HttpRequest &req, const LocationConfig &loc, const serverConfig &cfg, const std::string &cleanedPath, connectionInfo &connec)
{
	HttpResponse *response;
	char *args[2];
	const char *body;
	int inputPipe[2];
	int outputPipe[2];
	pid_t pid;
	size_t bodyLen;
	size_t totalWritten;
	size_t written;
	size_t i;
	std::string scriptPath;
	std::string bodyStr;
	std::string output;
	std::vector<char *> envp;
	std::vector<std::string> env_vec;

	env_vec = createCGI_ENV(req, loc, cfg);

	i = 0;
	while (i < env_vec.size())
	{
		envp.push_back(const_cast<char *>(env_vec[i].c_str()));
		i++;
	}
	envp.push_back(NULL);

	scriptPath = getFullPath(cleanedPath, loc);
	args[0] = const_cast<char *>(scriptPath.c_str());
	args[1] = NULL;

	if (!fileExists(scriptPath))
	{
		response = new HttpResponse();
		response->setStatus(404);
		serveErrorPage(404, cfg, response);
		return (response);
	}
	if (access(scriptPath.c_str(), R_OK | X_OK) != 0)
	{
		response = new HttpResponse();
		response->setStatus(403);
		serveErrorPage(403, cfg, response);
		return (response);
	}

	if (pipe(inputPipe) == -1 || pipe(outputPipe) == -1)
	{
		response = new HttpResponse();
		if (inputPipe[0] != -1)
			close(inputPipe[0]);
		if (inputPipe[1] != -1)
			close(inputPipe[1]);
		if (outputPipe[0] != -1)
			close(outputPipe[0]);
		if (outputPipe[1] != -1)
			close(outputPipe[1]);
		response->setStatus(500);
		serveErrorPage(500, cfg, response);
		return (response);
	}

	pid = fork();

	if (pid < 0)
	{
		response = new HttpResponse();
		close(inputPipe[0]);
		close(inputPipe[1]);
		close(outputPipe[0]);
		close(outputPipe[1]);
		response->setStatus(500);
		serveErrorPage(500, cfg, response);
		return (response);
	}
	else if (pid == 0)
	{
		dup2(inputPipe[0], STDIN_FILENO);
		dup2(outputPipe[1], STDOUT_FILENO);

		close(inputPipe[1]);
		close(outputPipe[0]);
		close(inputPipe[0]);
		close(outputPipe[1]);

		std::cerr << "execve path: " << scriptPath << std::endl;

		execve(args[0], args, &envp[0]);

		std::perror("execve");
		std::exit(1);
	}
	else
	{
		close(inputPipe[0]);
		close(outputPipe[1]);

		if (req.getMethod() == "POST")
		{
			bodyStr = req.getBody();
			body = bodyStr.c_str();
			bodyLen = bodyStr.size();
			totalWritten = 0;
			while (totalWritten < bodyLen)
			{
				written = write(inputPipe[1], body + totalWritten, bodyLen - totalWritten);
				if (written < 0)
				{
					response = new HttpResponse();
					close(inputPipe[1]);
					close(outputPipe[0]);
					response->setStatus(500);
					serveErrorPage(500, cfg, response);
					return (response);
				}
				totalWritten += written;
			}
		}
		close(inputPipe[1]);

		connec.cgi_pid = pid;
		connec.cgi_start = time(NULL);
		connec.cgi_wait = true;
		connec.cgi_fd = outputPipe[0];
		connec.in_buffer.clear();
	}
	return (NULL);
}

void parseCGI_Output(const std::string &output, HttpResponse *response)
{
	int statusCode;
	bool statusSet;
	size_t colonPos;
	size_t headerEnd;
	size_t bodyStart;
	std::string headers;
	std::string body;
	std::string line;
	std::string key;
	std::string value;
	std::string transferEncoding;
	std::istringstream headerStream;
	std::ostringstream len;

	headerEnd = output.find("\r\n\r\n");
	bodyStart = headerEnd + 4;
	headers = output.substr(0, headerEnd);
	body = output.substr(bodyStart);
	headerStream.str(headers);
	statusSet = false;

	// parse CGI headers line by line
	while (std::getline(headerStream, line))
	{
		if (!line.empty() && line[line.length() - 1] == '\r')
			line.erase(line.length() - 1);
		if (line.empty())
			continue;
		colonPos = line.find(':');
		if (colonPos != std::string::npos)
		{
			key = line.substr(0, colonPos);
			value = line.substr(colonPos + 1);
			while (!value.empty() && (value[0] == ' ' || value[0] == '\t'))
				value.erase(0, 1);
			if (toLower(key) == "status")
			{
				std::istringstream statusStream(value);
				statusStream >> statusCode;
				if (!statusStream.fail())
				{
					response->setStatus(statusCode);
					statusSet = true;
				}
				else
					response->setHeader(key, value);
			}
			else
				response->setHeader(key, value);
		}
	}
	if (!statusSet)
		response->setStatus(200);
	if (response->getHeader("Connection").empty())
		response->setHeader("Connection", "close");
	response->setBody(body);
	transferEncoding = toLower(response->getHeader("Transfer-Encoding"));
	if (transferEncoding == "chunked")
		response->enableChunked();
	else if (response->getHeader("Content-Length").empty() && !response->body.empty())
		response->setContentLength();
}

std::string generateErrorPage(int code, const std::string &message)
{
	std::ostringstream html;

	html << "<html><head><title>" << code << " " << message << "</title>"
		 << "<style>"
		 << "body { text-align: center; margin-top: 10%; font-family: Arial, sans-serif; }"
		 << "</style>"
		 << "</head><body>"
		 << "<h1>" << code << " - " << message << "</h1>"
		 << "<p>The server encountered an issue handling your request.</p>"
		 << "</body></html>";

	return (html.str());
}

std::string getMimeType(const std::string &path)
{
	size_t pos;
	std::string ext;

	pos = path.rfind('.');
	if (pos == std::string::npos)
		return ("text/plain");

	ext = path.substr(pos);
	if (ext == ".html" || ext == ".htm")
		return ("text/html");
	else if (ext == ".css")
		return ("text/css");
	else if (ext == ".gif")
		return ("image/gif");
	else if (ext == ".ico")
		return ("image/x-icon");
	else if (ext == ".jpg" || ext == ".jpeg")
		return ("image/jpeg");
	else if (ext == ".js")
		return ("application/javascript");
	else if (ext == ".json")
		return ("application/json");
	else if (ext == ".pdf")
		return ("application/pdf");
	else if (ext == ".png")
		return ("image/png");
	else if (ext == ".svg")
		return ("image/svg+xml");
	else if (ext == ".txt")
		return ("text/plain");
	else
		return ("application/octet-stream");
}
