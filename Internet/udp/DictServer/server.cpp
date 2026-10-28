#include<iostream>
#include "echo_server.hpp"
#include "Dict.hpp"
using namespace ph;


void usage(const std::string &process)
{
    std::cerr << "Using error! You should use " << process << ":\n";
    std::cerr << process << " port" <<"\n";
}

// ./server ip port
int main(int argc, char* argv[])
{
    if(argc != 2)
    {
        usage(argv[0]);
        return ph::ARGS_ERR;
    }

    ENABLE_MONITOR_LOG_STRATEGY();
    //网络服务，处理IO问题
    uint16_t port = std::stoi(argv[1]);

    //定义字典
    Dictary dic;

    //lambda表达式，绑定上下两层，解决翻译问题
    std::unique_ptr<udp_server> udp_ptr = std::make_unique<udp_server>([&dic](const std::string &word)->std::string{
        return dic.translate(word);
    }, port);
    udp_ptr->init();
    udp_ptr->start();

    return 0;
}