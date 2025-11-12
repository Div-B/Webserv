#include "connection.hpp"

std::vector<connectionInfo*> Connection::_all;

const std::vector<connectionInfo*>& Connection::get_all()
{
	return(_all);
}

connectionInfo	*Connection::findCgiConnec(int fd)
{
	size_t	i;

	i = 0;
	while (i <_all.size())
	{
		if(_all[i]->cgi_wait && _all[i]->cgi_fd == fd)
			return (_all[i]);
		i++;
	}
	return (NULL);
}

std::string	ipToString(in_addr addr)
{
	unsigned int	ip;
	std::string	ip_str;
	std::ostringstream ss;

	ip = ntohl(addr.s_addr);
	ss << ((ip >> 24) & 0xFF) << '.'
		<<((ip >> 16) & 0xFF) << '.'
		<<((ip >> 8) & 0xFF) << '.'
		<<((ip &0xFF));
	ip_str = ss.str();
	std::cout << ip_str << std::endl;
	return (ip_str);
}

void	Connection::init(int fd, const std::vector<serverConfig>& servers)
{
	connectionInfo*	connec;
	std::string	host;
	std::string	ip_local;
	int	port_local;
	size_t	i;
	size_t	j;
	size_t	k;
	sockaddr_in	addr;
	socklen_t	addr_len;

	connec = new connectionInfo();
	connec->fd = fd;
	connec->in_buffer.clear();
	connec->out_buffer.clear();
	connec->request = new HttpRequest();
	connec->response = NULL;
	connec->config = NULL;
	connec->keep_alive = false;
	connec->requests_handled = 0;
	connec->last_active = NULL;
	host = connec->request->getHeader("Host");
	addr_len = sizeof(addr);
	getsockname(fd, (sockaddr*)&addr, &addr_len);
	ip_local = ipToString(addr.sin_addr);
	port_local = ntohs(addr.sin_port);
	i = 0;
	while (i < servers.size())
	{
		j = 0;
		while (j < servers[i].listen_address.size())
		{
			if (servers[i].listen_address[j].first == ip_local &&
				servers[i].listen_address[j].second == port_local)
			{
				if (!servers[i].server_name.empty())
				{
					k = 0;
					while (k < servers[i].server_name.size())
					{
						if (toLower(servers[i].server_name[k]) == toLower(host))
						{
							connec->config = &servers[i];
							_all.push_back(connec);
							return ;
						}
						k++;
					}
				}
				if (!connec->config)
					connec->config = &servers[i];
			}
			j++;
		}
		i++;
	}
	if (!connec->config)
	{
		close(fd);
		delete connec->request;
		delete connec;
		throw std::runtime_error("Error: No matching server config found.");
	}
	_all.push_back(connec);
}


connectionInfo*	Connection::findState(int fd)
{
	size_t	i;

	i = 0;
	while (i < _all.size())
	{
		if (_all[i]->fd == fd)
			return _all[i];
		i++;
	}
	return (NULL);
}
void	Connection::onRead(int fd, server& srv)
{
	char	buf[4096];
	ssize_t	n;
	std::string	connectionHeader;
	connectionInfo*	connec;
	HttpResponse	*resp;

	connec = findState(fd);
	if (!connec)
		return ;
	n = recv(fd, buf, sizeof(buf), 0);
	if (n > 0)
	{
		connec->last_active = time(NULL);
		connec->in_buffer.append(buf, n);
		if (!connec->request->parse(connec->in_buffer))
			return ;
		connectionHeader = toLower(connec->request->getHeader("Connection"));
		if (connectionHeader == "keep-alive" || connectionHeader.empty())
			connec->keep_alive = true;
		else
			connec->keep_alive = false;

		resp = Router::route(*connec->request, *connec->config, *connec);
		if (resp)
		{
			if (connec->response)
				delete connec->response;
			connec->response = resp;

			if (!resp->has_content_length && !resp->is_chunked && !resp->body.empty())
				connec->keep_alive = false;
			
			connec->requests_handled++;
			
			if (connec->requests_handled >= 100)
				connec->keep_alive = false;

			if (connec->keep_alive)
				connec->response->setHeader("Connection", "keep-alive");
			else
				connec->response->setHeader("Connection", "close");
			connec->out_buffer = resp->toString();
		}
	}
	else
		srv.closeConnection(fd);
}

void	Connection::onWrite(int fd, server& srv)
{
	ssize_t	n;
	connectionInfo*	connec;

	connec = findState(fd);
	if (!connec || connec->out_buffer.empty())
		return ;
	n = send(fd, connec->out_buffer.c_str(), connec->out_buffer.size(), 0);
	if (n > 0)		
	{
		connec->last_active = time(NULL);
		connec->out_buffer.erase(0, n);
		if (connec->out_buffer.empty() && !connec->cgi_wait)
		{
			if (connec->keep_alive)
			{
				if (connec->request)
					delete connec->request;
				if (connec->response)
					delete connec->response;
				connec->request = new HttpRequest();
				connec->in_buffer.clear();
				connec->out_buffer.clear();
				connec->response = NULL;
			}
			else
				srv.closeConnection(fd);
		}
	}
	else
		srv.closeConnection(fd);
}

void	Connection::cleanup(int fd)
{
	size_t	i;

	i = 0;
	while (i < _all.size())
	{
		if (_all[i]->fd == fd)
		{
			delete _all[i]->request;
			delete _all[i]->response;
			delete _all[i];
			_all.erase(_all.begin() + i);
			break;
		}
		i++;
	}
}

void	Connection::cleanAll()
{
	size_t	i;

	i = 0;
	while (i < _all.size())
	{
		delete _all[i]->request;
		delete _all[i]->response;
		delete _all[i];
		i++;
	}
	_all.clear();
}
