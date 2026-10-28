#pragma once
#include <iostream>
#include <string>
#include <functional>
#include <cstring>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "log.hpp"
#include "Inetaddr.hpp"
#include "Thread.hpp"
#include "threadpool.hpp"

using namespace mylog;
using task_t = std::function<void()>;
using handler_t = std::function<std::string(std::string)>;
using tip_t = std::function<std::string()>;

enum
{
    SUCCESS = 0,
    USAGE_ERR,
    SOCK_ERR,
    BIND_ERR,
    LISTEN_ERR,
    FORK_ERR,
};

static const int gbaglog = 16;

namespace ph
{
    class tcp_server
    {
    public:
        tcp_server(uint16_t port)
            : _listenfd(-1), _port(port)
        {
        }
        void init()
        {
            // 1. creat socket
            _listenfd = socket(AF_INET, SOCK_STREAM, 0);
            if (_listenfd == -1)
            {
                LOG(loggrade::FATAL) << "socket error";
                exit(SOCK_ERR);
            }

            // 2. 填充本地IP
            struct sockaddr_in local;
            memset(&local, 0, sizeof(local));
            local.sin_family = AF_INET;
            local.sin_port = htons(_port);
            local.sin_addr.s_addr = INADDR_ANY;

            // 3. bind
            int n = bind(_listenfd, (struct sockaddr *)&local, sizeof(local));
            if (n < 0)
            {
                LOG(loggrade::FATAL) << "bind error";
                exit(BIND_ERR);
            }

            // 4. set listen
            n = listen(_listenfd, gbaglog);
            if (n < 0)
            {
                LOG(loggrade::FATAL) << "set listen error";
                exit(LISTEN_ERR);
            }
            LOG(loggrade::INFO) << "server init success! The listenfd is " << _listenfd;
        }

        void Register(const handler_t cb, const tip_t tip)
        {
            _cb = cb;
            _commandTips = tip;
        }

        void Commandline(int sockfd, const ph::InetAddr &client)
        {
            if (_commandTips == nullptr)
            {
                LOG(loggrade::WARNING) << "The funcional treatment of string is not set";
                return;
            }
            std::string result = _commandTips();
            write(sockfd, result.c_str(), result.size());
        }

        int handlerIO(int sockfd, const ph::InetAddr &client)
        {
            char inbuffer[1024];
            ssize_t n = read(sockfd, inbuffer, sizeof(inbuffer) - 1);
            if (n < 0)
            {
                LOG(loggrade::ERROR) << "read error";
                return -1;
            }
            else if (n == 0)
            {
                LOG(loggrade::INFO) << "client close";
                return 0;
            }
            else
            {
                if (_cb == nullptr)
                {
                    LOG(loggrade::WARNING) << "The funcional treatment of string is not set";
                    return -1;
                }
                inbuffer[n] = '\0';
                std::string result;
                result = _cb(inbuffer);

                n = write(sockfd, result.c_str(), result.size());
                return n;
            }
        }

        void service(int sockfd, const ph::InetAddr &client)
        {
            while (true)
            {
                Commandline(sockfd, client);
                if (handlerIO(sockfd, client) <= 0)
                    break;
            }
        }

        void start()
        {
            while (true)
            {
                struct sockaddr_in client;
                socklen_t len = sizeof(client);
                // 5. 获取一个连接
                int sockfd = accept(_listenfd, (struct sockaddr *)&client, &len);
                if (sockfd < 0)
                {
                    LOG(loggrade::WARNING) << "accept error";
                    continue;
                }
                else
                {
                    ph::InetAddr cliaddr(client);
                    LOG(loggrade::DEBUG) << "accept success, the sockfd is " << sockfd;

                    demo::threadpool<task_t>::getpoolptr()->push(
                        [this, sockfd, cliaddr]()
                        {
                            this->service(sockfd, cliaddr);
                            close(sockfd);
                        });
                };
            }
        }
        ~tcp_server()
        {
            close(_listenfd);
        }

    private:
        int _listenfd;
        uint16_t _port;
        handler_t _cb;
        tip_t _commandTips;
    };
};