#ifndef SERVER_HPP
#define SERVER_HPP

#include <arpa/inet.h>
#include <cstring>
#include <fcntl.h>
#include <iostream>
#include <netdb.h>
#include <netinet/in.h>
#include <poll.h>
#include <unistd.h>
#include <vector>
#include <signal.h>
#include <stdexcept>
#include <string>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include "server.hpp"
#include "configParser.hpp"
#include "connection.hpp"

struct connectionInfo;
class	server
{
	public:
		server(const std::vector<serverConfig>& configs);
		void	run();
		void	cleanup();
		void	closeConnection(int fd);

	private:
		std::vector<serverConfig> _servers;
		std::vector<int>	_listen_fds;
		std::vector<struct pollfd>	_fds;
		std::vector<int>	_toDelete;
		void	setupListeners();
		void	handleEvents();
		void	acceptClient(int listen_fd);
		bool	fd_inList(const std::vector<pollfd> &fds, int fd);
		void	handleCgiRead(int fd, connectionInfo* ci);
};

extern volatile sig_atomic_t	exit_flag;


#endif
