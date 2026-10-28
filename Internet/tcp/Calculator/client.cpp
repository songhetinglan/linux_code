#include <iostream>
#include <string>
#include "client.hpp"
#include "protocol.hpp"

void usage(const char *arg)
{
    std::cerr << "Using " << arg << "error ! You should :" << std::endl;
    std::cerr << arg << " server_ip server_port" <<std::endl;
}

int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        usage(argv[0]);
        return 1;
    }

    std::string ip = argv[1];
    uint16_t port = std::stoi(argv[2]);

    std::unique_ptr<Protocol> protocol = std::make_unique<Protocol>(
        [](const Response &res)
        {
            if (res.get_code() == 0)
                std::cout << ">" << res.get_result() << std::endl;
            else
                std::cerr << "> error! The code is " << res.get_code() << std::endl;
        });

    demo::TCPclient client(ph::InetAddr(ip, port));
    client.Register(
        [&client, &protocol]()
        {
            while (true)
            {
                auto sock_ptr = client.get_sock_ptr();
                std::string expression;
                std::cout << "Input your expression#";
                std::getline(std::cin, expression);
                if (expression == "0")
                    break;
                sock_ptr->Send(protocol->Client_pack(expression));

                
                std::string json_outstr;
                sock_ptr->Recv(&json_outstr);
                protocol->Client_Parse(json_outstr);
            }
        });

    client.Excute();
    return 0;
}