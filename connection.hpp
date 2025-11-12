#ifndef CONNECTION_HPP
#define CONNECTION_HPP

#include <arpa/inet.h>
#include "configParser.hpp"
#include "HttpRequest.hpp"
#include "HttpResponse.hpp"
#include "Router.hpp"
#include "server.hpp"

class HttpRequest;
class HttpResponse;
class server;

struct  connectionInfo
{
	int	fd;
	int	requests_handled;
	bool	keep_alive;
	time_t	last_active;
	std::string	in_buffer;
	std::string	out_buffer;
	HttpRequest*	request;
	HttpResponse*	response;
	const serverConfig*	config;
	
	pid_t cgi_pid;
	time_t cgi_start;
	bool cgi_wait;
	int cgi_fd;
};

class	Connection
{
	public:
		static void	init(int fd, const std::vector<serverConfig>& servers);
		static void	onRead(int fd, server& srv);
		static void	onWrite(int fd, server& srv);
		static void	cleanup(int fd);
		static void	cleanAll();
		static connectionInfo*	findState(int fd);
		static const std::vector<connectionInfo *>&	get_all();
		static connectionInfo*	findCgiConnec(int fd);
	private:
		static std::vector<connectionInfo*>	_all;
};

std::string ipToString(in_addr addr);
std::string toLower(const std::string &str);

#endif
