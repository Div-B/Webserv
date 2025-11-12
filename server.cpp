#include "server.hpp"
#define CGI_TIMEOUT 5

server::server(const std::vector<serverConfig> &configs) : _servers(configs)
{
	setupListeners();
	_toDelete.reserve(4096);
}

bool	server::fd_inList(const std::vector<pollfd> &fds, int fd)
{
	size_t	i;

	i = 0;

	while (i < fds.size())
	{
		if (fds[i].fd == fd)
			return (true);
		i++;
	}
	return (false);
}

void	server::handleCgiRead(int fd, connectionInfo *ci)
{
	int	status;
	char	buf[4096];
	size_t	i;
	size_t	headerEnd;
	ssize_t	n;

	i = 0;
	n = read(fd, buf, sizeof(buf));

	if (n > 0)
	{
		ci->in_buffer.append(buf, static_cast<size_t>(n));
		return ;
	}

	close(fd);

	while (i < _fds.size())
	{
		if (_fds[i].fd == fd)
		{
			_fds.erase(_fds.begin() + i);
			break ;
		}
		i++;
	}

	ci->cgi_wait = false;

	if (ci->cgi_pid > 0)
	{
		waitpid(ci->cgi_pid, &status, WNOHANG);
		ci->cgi_fd = -1;
		ci->cgi_pid = -1;
	}
	if (ci->response)
	{
		delete ci->response;
		ci->response = NULL;
	}
	ci->response = new HttpResponse();

	headerEnd = ci->in_buffer.find("\r\n\r\n");
	if (headerEnd == std::string::npos)
	{
		ci->response->setStatus(500);
		if (ci->config)
			serveErrorPage(500, *ci->config, ci->response);
	}
	else
		parseCGI_Output(ci->in_buffer, ci->response);
	ci->out_buffer = ci->response->toString();
	Connection::onWrite(ci->fd, *this);
	closeConnection(ci->fd);
}

// set up TCP listeners
void server::setupListeners()
{
	int fd;
	int on;
	int status;
	int port;
	size_t i;
	size_t j;
	std::string host;
	std::stringstream ss;
	const serverConfig *sc;
	sockaddr_in address;
	addrinfo criteria;
	addrinfo *result;
	pollfd pfd;

	i = 0;
	while (i < _servers.size())
	{
		sc = &_servers[i];
		j = 0;
		while (j < sc->listen_address.size())
		{
			host = sc->listen_address[j].first;
			port = sc->listen_address[j].second;
			fd = socket(AF_INET, SOCK_STREAM, 0);
			if (fd < 0)
				throw std::runtime_error("Error: socket failed.");
			if (fcntl(fd, F_SETFL, O_NONBLOCK) < 0)
			{
				close(fd);
				throw std::runtime_error("Error: fcntl() failed.");
			}
			on = 1;
			if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on)) < 0)
			{
				close(fd);
				throw std::runtime_error("Error: setsockopt() failed.");
			}
			result = NULL;
			memset(&criteria, 0, sizeof(criteria));
			criteria.ai_family = AF_INET;
			criteria.ai_socktype = SOCK_STREAM;
			status = getaddrinfo(host.c_str(), NULL, &criteria, &result);
			if (status != 0 || result == NULL)
			{
				close(fd);
				throw std::runtime_error("Error: getaddrinfo failed");
			}
			memset(&address, 0, sizeof(address));
			address.sin_family = AF_INET;
			address.sin_port = htons(port);
			address.sin_addr = ((sockaddr_in *)(result->ai_addr))->sin_addr;
			freeaddrinfo(result);
			if (bind(fd, (sockaddr *)&address, sizeof(address)) < 0)
			{
				close(fd);
				throw std::runtime_error("Error: bind() failed.");
			}
			if (listen(fd, SOMAXCONN) < 0)
			{
				close(fd);
				throw std::runtime_error("Error: listen failed");
			}
			_listen_fds.push_back(fd);
			pfd.fd = fd;
			pfd.events = POLLIN;
			pfd.revents = 0;
			_fds.push_back(pfd);
			std::cout << "Listening on " << host << ":" << port << "\n";
			j++;
		}
		i++;
	}
}
void server::run()
{
	while (!exit_flag)
	{
		for(size_t i = 0; i < _fds.size(); ++i)
		{
			int fd = _fds[i].fd;
			_fds[i].revents =0;

			if (std::find(_listen_fds.begin(),_listen_fds.end(), fd) != _listen_fds.end())
			{
				_fds[i].events = POLLIN;
			}
			else if (Connection::findCgiConnec(fd))
			{
				_fds[i].events = POLLIN | POLLHUP;
			}
			else
			{
				_fds[i].events = POLLIN|POLLOUT;
			}
		}
		{

			const std::vector<connectionInfo *> &connections = Connection::get_all();
			for (size_t j =0; j < connections.size(); ++j)
			{
				connectionInfo *ci = connections[j];
				if (ci->cgi_wait && ci->cgi_fd >=0 && !fd_inList(_fds, ci->cgi_fd))
				{
					pollfd pfd;
					pfd.fd = ci->cgi_fd;
					pfd.events = POLLIN|POLLHUP;
					pfd.revents = 0;
					_fds.push_back(pfd);
				}
			}
			
		}
		if (_fds.empty())
		continue ;
		int ret = poll(&_fds[0], _fds.size(), 30000);
		if (ret < 0)
		{
			if (errno == EINTR)
				continue ;
			throw std::runtime_error("Error: poll error.");
		}
		handleEvents();
		if (exit_flag)
			break ;
	}
}
void server::handleEvents()
{
	connectionInfo *ci;

	time_t now = time(NULL);
	_toDelete.clear();
	const std::vector<connectionInfo*>& allConns = Connection::get_all();
	for (size_t i = 0; i < _fds.size(); ++i)
	{
		int fd = _fds[i].fd;
		short rev = _fds[i].revents;

		const int flags = POLLIN|POLLHUP;
		if (rev & flags)
		{
			if (std::find(_listen_fds.begin(), _listen_fds.end(), fd) != _listen_fds.end())
				acceptClient(fd);
			else if ((ci = Connection::findCgiConnec(fd)))
			{
					handleCgiRead(fd, ci);
			}
			else
			{
				Connection::onRead(fd,*this);
			}
		}
		if (rev & POLLOUT)
		{
			Connection::onWrite(fd, *this);
		}
		if (rev & (POLLHUP|POLLERR))
		{
			_toDelete.push_back(fd);
		}

	}
	for (size_t j = 0; j < allConns.size(); ++j)
	{
		ci = allConns[j];
		if (ci->cgi_wait && (now - ci->cgi_start) > CGI_TIMEOUT)
		{
			kill(ci->cgi_pid, SIGKILL);
			waitpid(ci->cgi_pid, NULL, WNOHANG);

			_toDelete.push_back(ci->fd);

			ci->cgi_wait = false;
			if (ci->response)
			{
				delete ci->response;
				ci->response = NULL;
			}
			ci->response = new HttpResponse();
			ci->response->setStatus(504);
			if (ci->config)
				serveErrorPage(504, *ci->config, ci->response);
			ci->out_buffer = ci->response->toString();
			Connection::onWrite(ci->fd,*this);
			delete ci->response;
		}
		else if (ci->keep_alive)
		{
			if (now - ci->last_active > 5)
				_toDelete.push_back(ci->fd);
		}
	}
	std::sort(_toDelete.begin(),_toDelete.end());
	_toDelete.erase(std::unique(_toDelete.begin(),_toDelete.end()),_toDelete.end());
	for(size_t i = 0; i <_toDelete.size(); ++i)
	{
		int fd = _toDelete[i];
		closeConnection(fd);
	}
}

void server::acceptClient(int listen_fd)
{
	int client_fd;
	sockaddr_in client;
	socklen_t len;
	pollfd pfd;

	len = sizeof(client);
	client_fd = accept(listen_fd, (sockaddr *)&client, &len);
	if (client_fd < 0)
		return;
	fcntl(client_fd, F_SETFL,O_NONBLOCK);
	pfd.fd = client_fd;
	pfd.events = POLLIN;
	pfd.revents = 0;
	_fds.push_back(pfd);
	Connection::init(client_fd, _servers);
}

void server::closeConnection(int fd)
{
	size_t i;

	i = 0;

	close(fd);
	Connection::cleanup(fd);
	while (i < _fds.size())
	{
		if (_fds[i].fd == fd)
		{
			_fds.erase(_fds.begin() + i);
			break;
		}
		i++;
	}
}

void server::cleanup()
{
	size_t i;

	i = 0;
	while (i < _fds.size())
	{
		close(_fds[i].fd);
		i++;
	}
	_fds.clear();
	_listen_fds.clear();
	Connection::cleanAll();
}
