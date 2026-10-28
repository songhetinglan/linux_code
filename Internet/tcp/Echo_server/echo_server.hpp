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
        static void TestIO(int sockfd, const ph::InetAddr &addr)
        {
            //短服务
            char inbuffer[1024];
            ssize_t n = read(sockfd, inbuffer, sizeof(inbuffer) - 1);
            if (n < 0)
            {
                LOG(loggrade::ERROR) << "read error" << sockfd;
            }
            else if (n == 0)
            {
                LOG(loggrade::INFO) << addr.get_info() << "client close";
            }
            else
            {
                inbuffer[n] = '\0';
                LOG(loggrade::DEBUG) << addr.get_info() << " say# " << inbuffer;

                // 处理消息
                std::string information = addr.get_info();
                information = information + "#" + inbuffer;
                write(sockfd, information.c_str(), information.size());
            }
            // //长服务
            // LOG(loggrade::DEBUG) << "client info is " << addr.get_info();
            // while(true)
            // {
            //     char inbuffer[1024];
            //     ssize_t n = read(sockfd, inbuffer, sizeof(inbuffer) - 1);
            //     if(n < 0)
            //     {
            //         LOG(loggrade::ERROR) << "read error"  << sockfd;
            //         break;
            //     }
            //     else if(n == 0)
            //     {
            //         LOG(loggrade::INFO) << addr.get_info() << "client close";
            //         break;
            //     }
            //     else
            //     {
            //         inbuffer[n] = '\0';
            //         LOG(loggrade::DEBUG) << addr.get_info() << " say# " << inbuffer;

            //         //处理消息
            //         std::string information = addr.get_info();
            //         information = information + "#" + inbuffer;
            //         write(sockfd, information.c_str(), information.size());
            //     }
            // }
            close(sockfd);
        }

        void Multiprocess(int listenfd, int sockfd, const InetAddr &client)
        {
            pid_t id = fork();
            if (id < 0)
            {
                LOG(loggrade::FATAL) << "fork error";
                exit(FORK_ERR);
            }
            else if (id == 0)
            {
                close(listenfd);
                // if(fork() > 0) exit(0);

                TestIO(sockfd, client);
                exit(0);
            }
            else
            {
                close(sockfd);
                // pid_t rid = waitpid(id, nullptr, 0);
                // (void)rid;
            }
        }

        void start()
        {
            // signal(SIGCHLD, SIG_IGN);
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

                    // //0.0：directly call
                    // TestIO(sockfd, cliaddr);
                    // //0.1: Multiprocess
                    // Multiprocess(_listenfd, sockfd, cliaddr);
                    //0.2:threadpoool
                    demo::threadpool<task_t>::getpoolptr()->push(
                        [this, sockfd, cliaddr]()
                        {
                            TestIO(sockfd, cliaddr);
                        });
                };
            }
        }
        ~tcp_server()
        {
            close(_listenfd);
        }

        struct thread_data
        {
            int _sockfd;
            ph::InetAddr _usr_info;
            thread_data(int fd, const ph::InetAddr &info)
                : _sockfd(fd), _usr_info(info) {}
            ~thread_data() {}
        };

    private:
        int _listenfd;
        uint16_t _port;
    };
};