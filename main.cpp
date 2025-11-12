#include <iostream>

#include "configParser.hpp"
#include "server.hpp"

volatile sig_atomic_t exit_flag = 0;

void handle_sigint(int signum)
{
    (void)signum;
    exit_flag = 1;
}

int main(int argc, char *argv[])
{
    signal(SIGINT, handle_sigint);
    if (argc != 2)
    {
        std::cerr << "Usage: ./webserv <config_file.conf>" << std::endl;
        return 1;
    }

    try
    {

        ConfigParser parser(argv[1]);
        std::vector<serverConfig> configs = parser.parse();
        server s(configs);

        s.run();
        s.cleanup();
    }
    catch (const std::exception &e)
    {
        std::cerr << "error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
