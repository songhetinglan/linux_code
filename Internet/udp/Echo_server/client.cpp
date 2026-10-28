#include<iostream>
#include<string>
#include<arpa/inet.h>
#include<sys/socket.h>
#include<netinet/in.h>
#include<cstdlib>
#include<cstring>


//  ./client server_ip server_port

static void usage(const char* process)
{
    std::cerr << "Using error! You should use " << process << ":\n";
    std::cerr << process << " server_ip server_port" <<"\n";
}

int main(int argc, char* argv[])
{
    if(argc != 3)
    {
        usage(argv[0]);
        return 1;
    }
    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if(sockfd < 0)
    {
        std::cerr<<"socket error"<<std::endl;
        return 2;
    }
    std::string server_ip = argv[1];
    uint16_t server_port = std::stoi(argv[2]);

    struct sockaddr_in dest;
    memset(&dest, 0, sizeof(dest));
    dest.sin_family = AF_INET;
    dest.sin_addr.s_addr = inet_addr(server_ip.c_str());
    dest.sin_port = htons(server_port);

    
    
    //客户端需要有自己的IP+port
    //一般不要显式bind自己的IP+port。
    while(true)
    {
        //1. 获取用户输入的消息
        std::cout << "Please enter#";
        std::string input_str;
        std::getline(std::cin, input_str);

        //2. 发送数据给server,首次发送即自动bind 
        //一般来说，server的IP+port是被内置到client的
        //硬编码，内置文件，网络服务等
        ssize_t n = sendto(sockfd, input_str.c_str(), input_str.size(), 0, (struct sockaddr *)&dest, sizeof(dest));
        if(n < 0)
        {
            std::cerr<<"send error"<<std::endl;
        }
        else if(n > 0)
        {
            //读消息
            char inbuff[1024] = { 0 };
            struct sockaddr_in temp;
            socklen_t len = sizeof(temp);
            ssize_t m = recvfrom(sockfd, inbuff, sizeof(inbuff) - 1, 0, (struct sockaddr *)&temp, &len);
            if(m < 0)
            {
                std::cerr<<"read error"<<std::endl;
            }
            else if(m > 0)
            {
                inbuff[m] = '\0';
                std::cout<<inbuff<<std::endl;
            }
        }

    }

    return 0;
}