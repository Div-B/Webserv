#ifndef HTTPREQUEST_HPP
#define HTTPREQUEST_HPP

#include <cstdlib>
#include <string>
#include <map>
#include <sstream>
#include <algorithm>

class	HttpRequest
{
	private:
		std::string	method;
		std::string	path;
		std::string	version;
		std::string	body;
		std::map<std::string, std::string>	headers;
		bool	parseRequestLine(std::istringstream &stream);
		bool	parseHeaders(std::istringstream &stream);
		bool	parseBody(std::istringstream &stream);
	public:
		std::string	getHeader(const std::string& key) const;
		std::string	getMethod() const;
		std::string	getPath() const;
		std::string	getBody() const;
		bool	is_chunked;
		bool	parse(const std::string& raw);
};

std::string	trim(const std::string &str);
std::string	toLower(const std::string& str);

#endif
