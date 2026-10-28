#include <iostream>
#include <string>
#include <cstdlib>
#include <ctime>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "Inetaddr.hpp"

//  ./client server_ip server_port

static void usage(const char *process)
{
    std::cerr << "Using error! You should use " << process << ":\n";
    std::cerr << process << " server_ip server_port" << "\n";
}

int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        usage(argv[0]);
        return 1;
    }

    srand((unsigned int)time(nullptr));
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0)
    {
        std::cerr << "socket error" << std::endl;
        return 2;
    }

    std::string server_ip = argv[1];
    uint16_t server_port = std::stoi(argv[2]);

    ph::InetAddr addr(server_ip, server_port);

    int connect_n = -1, reconnect_num = 5;
    while (reconnect_num--)
    {
        // connect
        connect_n = connect(sockfd, (struct sockaddr *)addr.get_netaddr(), addr.get_netlen());
        if (connect_n < 0)
        {
            std::cerr << "connect to " << addr.get_info() << " fail!" << std::endl;
            usleep(rand()%100000 + 1);
            std::cout << "Reconnecting...";
        }
        else
            break;
    }
    if(connect_n < 0)
    {
        std::cerr <<"Reconnecting " << addr.get_info() << " failure!" <<std::endl;
        return 3;
    }

    // connect success, communication
    while (true)
    {
        std::string in_str;
        //std::cout << "Please enter$";
        char tips[128];
        ssize_t m = read(sockfd, tips, sizeof(tips) - 1);
        if(m < 0)
        {
            std::cerr << "read error" << std::endl;
            break;
        }
        else
        {
            tips[m] = '\0';
            std::cout << tips;
        }
        std::getline(std::cin, in_str);
        write(sockfd, in_str.c_str(), in_str.size());

        // read
        char inbuff[1024];
        ssize_t n = read(sockfd, inbuff, sizeof(inbuff) - 1);
        if (n < 0)
        {
            std::cerr << "read error" << std::endl;
            close(sockfd);
            return 4;
        }
        else if (n == 0)
        {
            std::cout << addr.get_info() << " connect close!" << std::endl;
            break;
        }
        else
        {
            inbuff[n] = '\0';
            std::cout << inbuff << std::endl;
        }
    }
    return 0;
}
