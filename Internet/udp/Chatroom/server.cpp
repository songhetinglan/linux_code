#include <iostream>
#include <memory>
#include <functional>
#include "chat_server.hpp" //获取事件
#include "threadpool.hpp"  //处理事件
#include "route.hpp"       //task
using namespace ph;
using task_t = std::function<void()>;

void usage(const std::string &process)
{
    std::cerr << "Using error! You should use " << process << ":\n";
    std::cerr << process << " port" << "\n";
}

// ./server ip port
int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        usage(argv[0]);
        return ph::ARGS_ERR;
    }

    ENABLE_MONITOR_LOG_STRATEGY();
    // 网络服务，处理IO问题
    uint16_t port = std::stoi(argv[1]);

    // 1. 线程池模块
    auto pool_ptr = demo::threadpool<task_t>::getpoolptr();

    // 2. 路由模块
    Route r;

    // 3. 网络模块
    // 单进程服务
    //  udp_server server(
    //      [&r](const InetAddr &addr)
    //      {
    //          r.Online_user(addr);
    //      },
    //      [&r](int sockfd, std::string msg)
    //      {
    //          r.Broadcast(sockfd, msg);
    //      }, port);
    // 多线程服务
    udp_server server(
        [&r](const InetAddr &addr)
        {
            r.Online_user(addr);
        },
        [&r, &pool_ptr](int sockfd, std::string msg)
        {
            pool_ptr->push(
                [&r, sockfd, msg]()
                {
                    r.Broadcast(sockfd, msg);
                });
            // auto t = std::bind(&Route::Broadcast, &r, sockfd, msg);
            // pool_ptr->push(t);
        },
        port);
    server.init();
    server.start();

    return 0;
}