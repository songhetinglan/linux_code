#pragma once
#include <iostream>
#include <string>
#include <cstring>
#include <functional>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

namespace ph
{
    // 描述客户端
    class InetAddr
    {
    public:
        InetAddr():_flag(false){}
        InetAddr(const struct sockaddr_in &address) : _address(address), _net_len(sizeof(_address)), _flag(true)
        {
            //_ip = inet_ntoa(_address.sin_addr);  //线程不安全。
            char ip_str[32];
            inet_ntop(AF_INET, &(_address.sin_addr), ip_str, sizeof(ip_str));
            _ip = ip_str;
            _port = ntohs(_address.sin_port);
        }
        InetAddr(const std::string &ip, uint16_t port) :_ip(ip), _port(port), _flag(true)
        {
            memset(&_address, 0, sizeof(_address));
            _address.sin_family = AF_INET;
            _address.sin_port = htons(_port); // h -> n
            //_address.sin_addr.s_addr = inet_addr(_ip.c_str());
            inet_pton(AF_INET, _ip.c_str(), &(_address.sin_addr));
            _net_len = sizeof(_address);
        }
        InetAddr(const InetAddr &addr) = default;
        bool get_flag()const { return _flag; }
        struct sockaddr_in *get_netaddr() { return &_address; }
        std::string get_ip()const { return _ip; }
        std::string get_info()const { return "[" + _ip + ": " + std::to_string(_port) + "]"; }
        uint16_t get_port()const { return _port; }
        socklen_t get_netlen()const { return _net_len; }
        bool operator==(const InetAddr &addr)const{ return _ip == addr._ip && _port == addr._port; }
        InetAddr& operator=(InetAddr addr)
        {
            swap(addr);
            return *this;
        }
        void swap(InetAddr& addr)
        {
            std::swap(_address, addr._address);
            std::swap(_ip, addr._ip);
            std::swap(_port, addr._port);
            std::swap(_net_len, addr._net_len);
        }
        ~InetAddr() = default;

    private:
        // inet address
        struct sockaddr_in _address;
        // host address
        std::string _ip;
        uint16_t _port;
        socklen_t _net_len;
        bool _flag; //记录信息是否有效。
    };

#define CONV(address) ((struct sockaddr *)(address))
};
