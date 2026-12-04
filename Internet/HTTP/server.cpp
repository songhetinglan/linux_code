#include <iostream>
#include <string>
#include <memory>
#include "TCPserver.hpp" //网络服务层
#include "protocol.hpp"  //协议层
#include "task.hpp"

const std::string default_code_path = "./code_desc.ini";
const std::string default_file_path = "./profile.ini";
const std::string default_form_path = "./Content_Type.ini";

void usage(const char *arg)
{
    std::cerr << "Using " << arg << "error ! You should :" << std::endl;
    std::cerr << arg << std::endl;
    std::cerr << arg << " port" << std::endl;
    std::cerr << arg << " port code_path file_path form_path" <<std::endl;
}

int main(int argc, char *argv[])
{
    uint16_t port = 8080;
    std::string code_path = default_code_path;
    std::string file_path = default_file_path;
    std::string form_path = default_form_path;
    switch(argc)
    {
        default:
        usage(argv[0]);
        return 1;
        case 5: 
        code_path = argv[2];
        file_path = argv[3];
        form_path = argv[4];
        //fallthrough
        case 2:
        port = std::stoi(argv[1]);
        //fallthrough
        case 1: break;
    }
    

    // 1. load file
    ph::ConfigProtocol profile(ph::Config::instance(code_path, file_path, form_path));
    // 2. create protocol

    std::unique_ptr<ph::Protocol> protocol = std::make_unique<ph::Protocol>(profile);

    // 3. register service
    std::string default_uri = profile._wwwroot;
    protocol->Register("/Login", Login);
    //protocol->Register();


    // 3. create TCPserver
    std::unique_ptr<ph::TCPserver> t_ptr = std::make_unique<ph::TCPserver>(
        [&protocol](std::string &inbuff) -> std::string
        {
            return protocol->handlerHTTP(inbuff);
        },
        port);

    t_ptr->loop();
    return 0;
}