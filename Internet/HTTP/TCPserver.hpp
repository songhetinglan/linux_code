#pragma once
#include <iostream>
#include <memory>
#include <functional>
#include <unistd.h>
#include "Sock.hpp"
#include "threadpool.hpp"

static const int gport = 8080;

using callback_t = std::function<std::string(std::string &)>;
using task_t = std::function<void()>;

namespace ph
{
    class TCPserver
    {
    public:
        TCPserver(callback_t handler, uint16_t port = gport) : _port(port),
                                                               _tcp_ptr(std::make_unique<TcpSocket>()), _handler(handler) { _tcp_ptr->CreatTcpServerSock(_port); }
        void loop()
        {
            while (true)
            {
                auto sockfd = _tcp_ptr->Accepter();
                if (sockfd == nullptr)
                    continue;
                demo::threadpool<task_t>::getpoolptr()->push(
                    [this, sockfd]()
                    {
                        service(sockfd);
                        sockfd->Close();
                        return;
                    });
                // demo::thread* th = new demo::thread(
                //     [this, sockfd, th]()
                //     {
                //         service(sockfd);
                //         sockfd->Close();
                //         return;
                //     });
                // th->start();
                // th->detach();
            }
        }
        ~TCPserver()
        {
            LOG(loggrade::INFO) << "TCPserver destructor";
        }

    private:
        void service(std::shared_ptr<Socket> ptr)
        {
            std::string inbuff, outbuff;
            while (true)
            {
                ssize_t n = ptr->Recv(&inbuff);
                if (n == 0)
                {
                    LOG(loggrade::INFO) << "client close!";
                    return;
                }
                else if (n < 0)
                    return;
                else
                {
                    if (_handler != nullptr)
                        outbuff += _handler(inbuff); // 我们认为读到的是完整请求
                    if (outbuff.empty())
                        continue;
                    n = ptr->Send(outbuff);
                    if (n < 0)
                    {
                        LOG(loggrade::ERROR) << "send error";
                        continue;
                    }
                    outbuff.clear();
                }
            }
        }
        uint16_t _port;
        std::unique_ptr<TcpSocket> _tcp_ptr;
        callback_t _handler;
    };
};