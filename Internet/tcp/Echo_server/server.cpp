#include<iostream>
#include<memory>
#include<sys/socket.h>
#include<netinet/in.h>
#include<arpa/inet.h>
#include"echo_server.hpp"


void usage(const std::string &process)
{
    std::cerr << "Using error! You should use " << process << ":\n";
    std::cerr << process << " port" <<"\n";
}

// ./server port
int main(int argc, char* argv[])
{
    if(argc != 2)
    {
        usage(argv[0]);
        return USAGE_ERR;
    }

    ENABLE_MONITOR_LOG_STRATEGY();
    uint16_t port = std::stoi(argv[1]);
    std::unique_ptr<ph::tcp_server> tcp_ptr = std::make_unique<ph::tcp_server>(port);

    tcp_ptr->init();
    tcp_ptr->start();

    return 0;
}