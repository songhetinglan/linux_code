#include <iostream>
#include <string>
#include <memory>
#include "TCPserver.hpp"    //网络服务层
#include "protocol.hpp"     //协议层
#include "calc.hpp"         //业务层

void usage(const char *arg)
{
    std::cerr << "Using " << arg << "error ! You should :" <<std::endl;
    std::cerr << arg << " server_port" << std::endl;
}

int main(int argc, char *argv[])
{
    if(argc != 2)
    {
        usage(argv[0]);
        return 1;
    }

    uint16_t port = std::stoi(argv[1]);

    //1. creat calculator
    std::unique_ptr<calculator> cal_ptr = std::make_unique<calculator>();

    //2. create protocol

    std::unique_ptr<Protocol> protocol = std::make_unique<Protocol>(
        [&cal_ptr](const Request &req)->Response
        {
            return cal_ptr->Excute(req);
        });

    //3. create TCPserver
    std::unique_ptr<ph::TCPserver> t_ptr = std::make_unique<ph::TCPserver>(
        [&protocol](std::string &inbuff)->std::string
        {
            return protocol->Server_Parse(inbuff);
        }, port);

        
        t_ptr->loop();
    return 0;
}