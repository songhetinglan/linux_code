#include<iostream>
#include "echo_server.hpp"
using namespace ph;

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
        return ph::ARGS_ERR;
    }

    ENABLE_MONITOR_LOG_STRATEGY();
    uint16_t port = std::stoi(argv[1]);
    std::unique_ptr<udp_server> udp_ptr = std::make_unique<udp_server>(port);
    udp_ptr->init();
    udp_ptr->start();

    return 0;
}