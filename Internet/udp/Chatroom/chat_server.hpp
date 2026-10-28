#pragma once
#include <iostream>
#include <string>
#include<functional>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <strings.h>
#include "log.hpp"
#include"Inetaddr.hpp"

namespace ph
{
    using namespace mylog;
    using handler_addr_t = std::function<void(const InetAddr &)>;
    using handler_msg_t = std::function<void(int, std::string)>;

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
        udp_server(const handler_addr_t &handler_addr, const handler_msg_t &handler_msg, uint16_t port = default_port)
            :_sockid(-1), _port(port), _handler_addr(handler_addr), _handler_msg(handler_msg)
        {}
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
            // sockaddr_in local;
            // bzero(&local, sizeof(local));
            // local.sin_family = AF_INET;
            // local.sin_port = htons(_port); // h -> n
            // //local.sin_addr.s_addr = inet_addr(_ip.c_str());
            // local.sin_addr.s_addr = INADDR_ANY;
            InetAddr local("0.0.0.0", _port);

            // 3. bind addr_in
            int n = bind(_sockid, (sockaddr *)(local.get_netaddr()), local.get_netlen());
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
                    buffer[n] = '\0';

                    //1. check new user
                    InetAddr user(peer);
                    _handler_addr(user);

                    //2. 处理message
                    std::string client_address = "[" + user.get_ip() + ": " + std::to_string(user.get_port()) + "]# ";
                    std::string msg;
                    msg = client_address + "->" + buffer;
                    //[0.0.0.0: 8080]->[nick_name]# xxxxx
                    LOG(loggrade::DEBUG) << msg;
                    _handler_msg(_sockid, msg);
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
        handler_addr_t _handler_addr;
        handler_msg_t _handler_msg;
    };
};