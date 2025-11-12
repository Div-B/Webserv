#include "HttpRequest.hpp"

std::string HttpRequest::getMethod() const
{
	return (this->method);
}
std::string HttpRequest::getPath() const
{
	return (this->path);
}
std::string HttpRequest::getBody() const
{
	return (this->body);
}

std::string trim(const std::string &str)
{
	size_t first;
	size_t last;

	first = str.find_first_not_of(" \t\r\n");
	if (first == std::string::npos)
		return "";
	last = str.find_last_not_of(" \t\r\n");
	return (str.substr(first, (last - first + 1)));
}

std::string toLower(const std::string &str)
{
	std::string result;
	std::string::const_iterator itr;

	itr = str.begin();
	while (itr != str.end())
	{
		result += static_cast<char>(std::tolower(*itr));
		itr++;
	}
	return (result);
}

std::string HttpRequest::getHeader(const std::string &key) const
{
	std::string lower_key;
	std::map<std::string, std::string>::const_iterator itr;

	lower_key = toLower(key);
	itr = headers.find(lower_key);
	while (itr != headers.end())
	{
		if (toLower(itr->first) == lower_key)
			return (itr->second);
		itr++;
	}
	return ("");
}

bool HttpRequest::parseRequestLine(std::istringstream &stream)
{
	std::string line;
	std::string tmp_method;
	std::string tmp_path;
	std::string tmp_version;

	if (!std::getline(stream, line))
		return (false);
	line = trim(line);
	std::istringstream requestLine(line);
	if (!(requestLine >> tmp_method >> tmp_path >> tmp_version))
		return (false);
	if (tmp_method.empty() || tmp_path.empty() || tmp_version.substr(0, 5) != "HTTP/")
		return (false);
	if (tmp_version != "HTTP/1.1")
		return (false);
	method = tmp_method;
	path = tmp_path;
	version = tmp_version;
	return (true);
}

bool HttpRequest::parseHeaders(std::istringstream &stream)
{
	size_t i;
	size_t colon_pos;
	std::string line;
	std::string key;
	std::string lowerKey;
	std::string value;
	std::string last;
	bool isValid;
	char c;

	headers.clear();
	last.clear();
	while (std::getline(stream, line) && line != "\r")
	{
		if (line.empty() || trim(line).empty())
			break;
		if ((line[0] == ' ' || line[0] == '\t') && !last.empty())
			headers[last] += " " + trim(line);
		else
		{
			colon_pos = line.find(':');
			if (colon_pos == std::string::npos)
				continue;
			key = trim(line.substr(0, colon_pos));
			value = trim(line.substr(colon_pos + 1));
			isValid = !key.empty();
			i = 0;
			while (i < key.size() && isValid)
			{
				c = key[i];
				if (!(std::isalnum(c) || c == '!' || c == '#' || c == '$' || c == '%' || c == '&' || c == '\'' || c == '*' || c == '+' || c == '-' || c == '.' || c == '^' || c == '_' || c == '`' || c == '|' || c == '~'))
					isValid = false;
				i++;
			}
			if (!isValid)
				continue;
			lowerKey = toLower(key);
			headers[lowerKey] = value;
			last = lowerKey;
		}
	}
	return (true);
}

bool HttpRequest::parseBody(std::istringstream &stream)
{
	size_t length;
	std::string length_str;
	char *body_buffer;

	body.clear();
	length_str = getHeader("Content-Length");
	if (!length_str.empty())
	{
		for (size_t i = 0; i < length_str.size(); ++i)
		{
			if (!std::isdigit(static_cast<unsigned char>(length_str[i])))
				return false;
		}
		std::istringstream iss(length_str);
		if (!(iss >> length))
			return false;
		body_buffer = new char[length];
		stream.read(body_buffer, length);
		if (static_cast<size_t>(stream.gcount()) != length)
		{
			delete[] body_buffer;
			return (false);
		}
		body.assign(body_buffer, length);
		delete[] body_buffer;
	}
	return (true);
}


bool HttpRequest::parse(const std::string &raw)
{
	size_t len;
	size_t chunk_size;
	std::string line;
	std::string transfer_encoding;
	std::string chunk_line;
	std::string decoded;
	std::string chunkedData;
	std::string length_str;
	std::string line_after_chunk;
	std::istringstream stream(raw);
	std::stringstream chunkStream;
	char *chunk_buf;
	char *body_buf;

	is_chunked = false;
	body.clear();

	if (!parseRequestLine(stream))
		return (false);

	if (!parseHeaders(stream))
		return (false);

	transfer_encoding = toLower(getHeader("Transfer-Encoding"));
	if (transfer_encoding == "chunked")
	{
		is_chunked = true;
		chunkedData.assign(std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>());
		chunkStream.str(chunkedData);
		while (std::getline(chunkStream, chunk_line))
		{
			if (!chunk_line.empty() && chunk_line[chunk_line.size() - 1] == '\r')
				chunk_line.erase(chunk_line.size() - 1);
			std::istringstream sizeStream(chunk_line);
			sizeStream >> std::hex >> chunk_size;
			if (sizeStream.fail())
				return (false);
			if (chunk_size == 0)
				break;
			chunk_buf = new char[chunk_size];
			chunkStream.read(chunk_buf, chunk_size);
			if ((size_t)chunkStream.gcount() != chunk_size)
			{
				delete[] chunk_buf;
				return (false);
			}
			decoded.append(chunk_buf, chunk_size);
			delete[] chunk_buf;
			std::getline(chunkStream, line_after_chunk);
		}
		body = decoded;
	}
	else
	{
		length_str = getHeader("Content-Length");
		if (!length_str.empty())
		{
			len = static_cast<size_t>(strtoul(length_str.c_str(), NULL, 10));
			body_buf = new char[len];
			stream.read(body_buf, len);
			if ((size_t)stream.gcount() != len)
			{
				delete[] body_buf;
				return (false);
			}
			body.assign(body_buf, len);
			delete[] body_buf;
		}
	}
	return (true);
}
