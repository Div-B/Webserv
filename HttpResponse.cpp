#include "HttpResponse.hpp"

HttpResponse::HttpResponse()
{
	is_chunked = false;
	has_content_length = false;
}
std::string HttpResponse::getStatusMsg(int code) const
{
	if (code == 200)
		return ("OK");
	else if (code == 201)
		return ("Created");
	else if (code == 204)
		return ("No Content");
	else if (code == 301)
		return ("Moved Permanently");
	else if (code == 302)
		return ("Found");
	else if (code == 400)
		return ("Bad Request");
	else if (code == 403)
		return ("Forbidden");
	else if (code == 404)
		return ("Not Found");
	else if (code == 405)
		return ("Method Not Allowed");
	else if (code == 413)
		return ("Request Entity Too Large");
	else if (code == 500)
		return ("Internal Server Error");
	else if (code == 501)
		return ("Not Implemented");
	else if (code == 502)
		return ("Bad Gateway");
	else if (code == 503)
		return ("Service Unavailable");
	else if (code == 504)
		return ("Gateway Timeout");
	else
		return ("Unknown");
}

void HttpResponse::setStatus(int code)
{
	status_code = code;
	status_msg = getStatusMsg(code);
}

void HttpResponse::setHeader(const std::string &key, const std::string &value)
{
	headers[key] = value;
}

std::string	HttpResponse::getHeader(const std::string& key) const
{
	std::map<std::string, std::string>::const_iterator	itr;

	itr = headers.find(key);
	if (itr != headers.end())
		return (itr->second);
	return ("");
}

void	HttpResponse::setBody(const std::string& content)
{
	body = content;
}

void	HttpResponse::setContentLength()
{
	std::ostringstream	len;

	len << body.size();
	headers["Content-Length"] = len.str();
	has_content_length = true;
	is_chunked = false;
}

void	HttpResponse::enableChunked()
{
	headers["Transfer-Encoding"] = "chunked";
	is_chunked = true;
	has_content_length = false;
}

std::string	HttpResponse::toString() const
{
	std::ostringstream	chunk;
	std::ostringstream	response;
	std::string::size_type	pos;
	std::string::size_type	chunkSize;
	std::string::size_type	len;	
	std::map<std::string, std::string>::const_iterator	itr;

	itr = headers.begin();
	response << "HTTP/1.1 " << status_code << " " << status_msg << "\r\n";
	while (itr != headers.end())
	{
		response << itr->first << ": " << itr->second << "\r\n";
		itr++;
	}
	response << "\r\n";
	if (is_chunked)
	{
		pos = 0;
		chunkSize = 1024;
		while (pos < body.size())
		{
			len = std::min(chunkSize, body.size() - pos);
			chunk << std::hex << len << "\r\n";
			chunk << body.substr(pos, len) << "\r\n";
			pos += len;
		}
		chunk << "0\r\n\r\n";
		response << chunk.str();
	}
	else
		response << body;
	return (response.str());
}
