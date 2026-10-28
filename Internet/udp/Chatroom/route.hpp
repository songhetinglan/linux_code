#pragma once
#include<iostream>
#include<string>
#include<memory>

#include<sys/socket.h>
#include"lock.hpp"
#include"log.hpp"
#include"usrlist.hpp"


namespace ph
{
    class Route
    {
    public:
        Route():_usrs_ptr(std::make_unique<usrlist>()){}
        void Online_user(const InetAddr &addr)
        {
            mutexgraud lock(_lock);
            _usrs_ptr ->adduser(addr);
        }
        void Offline_user(const InetAddr &addr)
        {
            mutexgraud lock(_lock);
            _usrs_ptr ->deluser(addr);
        }
        void Broadcast(int sockfd, std::string message)
        {
            mutexgraud lock(_lock);
            auto &usrs = _usrs_ptr->get_all();
            for(auto &user: usrs)
            {
                LOG(loggrade::DEBUG) <<"test message: " <<message;
                sendto(sockfd, message.c_str(), message.size(), 0, (struct sockaddr *)user.get_netaddr(), user.get_netlen());
            }
        }
        ~Route(){}
    private:
        std::unique_ptr<usrlist> _usrs_ptr;
        mutex _lock;
    };
};