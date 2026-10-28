#include <iostream>
#include <string>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <cstdlib>
#include <cstring>
#include "Thread.hpp"
#include "Inetaddr.hpp"

int sockfd = -1;
std::string server_ip;
uint16_t server_port = 0;

//  ./client server_ip server_port

static void usage(const char *process)
{
    std::cerr << "Using error! You should use " << process << ":\n";
    std::cerr << process << " server_ip server_port" << "\n";
}

inline std::string Online(ph::InetAddr &dest)
{
            std::string nick_name, notice;
            std::cout<<"Please set Your Nick name#";
            std::getline(std::cin, nick_name);
            notice = "[" + nick_name + "], 加入了聊天\n";

            ssize_t n = sendto(sockfd, notice.c_str(), notice.size(), \
            0, (struct sockaddr *)dest.get_netaddr(), dest.get_netlen());

            if(n > 0)
                return nick_name;
            else
            {
                std::cerr<<" client open error" <<std::endl;
                exit(1);
            }
}

int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        usage(argv[0]);
        return 1;
    }
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0)
    {
        std::cerr << "socket error" << std::endl;
        return 2;
    }
    server_ip = argv[1];
    server_port = std::stoi(argv[2]);

    // creat thread
    demo::thread recever(
        []() 
        {
            while (true)
            {
                // 读消息
                char inbuff[1024] = {0};
                struct sockaddr_in temp;
                socklen_t len = sizeof(temp);
                ssize_t m = recvfrom(sockfd, inbuff, sizeof(inbuff) - 1, 0, (struct sockaddr *)&temp, &len);
                if (m < 0)
                {
                    std::cerr << "read error" << std::endl;
                }
                else if (m > 0)
                {
                    inbuff[m] = '\0';
                    std::cerr << inbuff << std::endl;//故意为之，为了区分Please enter#消息。
                    //一个写在1号文件fd中，这个写在2号文件fd中
                }
            }
        });

    demo::thread sender(
        []()
        { 
            ph::InetAddr dest(server_ip, server_port);

            std::string nick_name = Online(dest);


            while(true)
            {
                // 1. 获取用户输入的消息
                std::cout << "Please enter#";
                std::string input_str;
                std::getline(std::cin, input_str);
                std::ostringstream oss;
                oss << "[" << nick_name << "]# " << input_str;
                input_str = oss.str();
                // 2. 发送数据给server,首次发送即自动bind
                // 一般来说，server的IP+port是被内置到client的
                // 硬编码，内置文件，网络服务等

                //std::cout<<"client.cpp test input_str# " << input_str <<std::endl;
                ssize_t n = sendto(sockfd, input_str.c_str(), input_str.size(), \
                0, (struct sockaddr *)dest.get_netaddr(), dest.get_netlen()); 
                (void)n;
            }
        });

    recever.start();
    sender.start();

    recever.join();
    sender.join();

    return 0;
}