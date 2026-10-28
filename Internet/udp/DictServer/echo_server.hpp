#pragma once
#include <iostream>
#include <string>
#include<functional>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <strings.h>
#include "log.hpp"

namespace ph
{
    using namespace mylog;
    using calback_t = std::function<std::string(const std::string &)>;

    static int default_port = 14159;

    enum
    {
        SUCCESS,
        SOCKET_ERR,
        ARGS_ERR,
        BIND_ERR
    };
    class udp_server
    {
    public:
        udp_server(const calback_t cb, uint16_t port = default_port)
            : _cb(cb), _sockid(-1), _port(port)
        {
        }
        ~udp_server() {  if(_sockid != -1)  close(_sockid); }
        void init()
        {
            // 1. init socket, 本质：打开网卡（文件）
            _sockid = socket(AF_INET, SOCK_DGRAM, 0);
            if (_sockid == -1)
            {
                LOG(loggrade::FATAL) << "socket create error!";
                exit(SOCKET_ERR);
            }
            LOG(loggrade::INFO) << "socket create success! The sockid is " << _sockid;

            // 2. create addr_in
            sockaddr_in local;
            bzero(&local, sizeof(local));
            local.sin_family = AF_INET;
            local.sin_port = htons(_port); // h -> n
            //local.sin_addr.s_addr = inet_addr(_ip.c_str());
            local.sin_addr.s_addr = INADDR_ANY;

            // 3. bind addr_in
            int n = bind(_sockid, (sockaddr *)&local, sizeof(local));
            if (n < 0)
            {
                LOG(loggrade::FATAL) << "bind error!\n";
                exit(BIND_ERR);
            }
            LOG(loggrade::INFO) << "bind success! The port is " << _port;
        }

        void start()
        {
            char buffer[1024];
            //认为通信双方传递字符串
            while(true)
            {
                sockaddr_in peer;
                socklen_t len = sizeof(peer);
                ssize_t n = recvfrom(_sockid, buffer, sizeof(buffer) - 1, 0, (sockaddr*)&peer, &len);
                if(n > 0)
                {
                    //获取客户端信息
                    uint16_t client_port = ntohs(peer.sin_port);
                    std::string client_ip = inet_ntoa(peer.sin_addr);
                    std::string client_address = "[" + client_ip + ": " + std::to_string(client_port) + "]";


                    //一般在写时，不会将"\0"写到文件里，因此读的时候也没有"\0".需要我们加上
                    buffer[n] = '\0';
                    // LOG(loggrade::DEBUG) << client_address << "#" << buffer;
                    // std::string message = "echo server: ";
                    // message += buffer;

                    std::string message = _cb(buffer);

                    sendto(_sockid, message.c_str(), message.size(), 0, (struct sockaddr *)&peer, len);
                }
                else{
                    LOG(loggrade::ERROR)<<"recvfrom error";
                }
            }
        }

    private:
        int _sockid;
        //std::string _ip;//192.168.0.1（点分十进制，内核一般不用。） & 4字节ip
        //服务器一般采用任意IP地址绑定，无需IP
        uint16_t _port;//一般由用户指定，且必须固定
        calback_t _cb;
    };
};