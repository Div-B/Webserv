#ifndef HTTPRESPONSE_HPP
#define HTTPRESPONSE_HPP

#include <string>
#include <sstream>
#include <map>

class	HttpResponse
{
	private:
		int	status_code;
		std::string	status_msg;
		std::map<std::string, std::string>	headers;

	public:
		HttpResponse();
		void	setStatus(int code);
		void	setHeader(const std::string& key, const std::string& value);
		void	setBody(const std::string& content);
		void	setContentLength();
		void	enableChunked();
		bool	is_chunked;
		bool	has_content_length;
		std::string	body;
		std::string	toString() const;
		std::string	getStatusMsg(int code) const;
		std::string	getHeader(const std::string& key) const;
};

#endif
