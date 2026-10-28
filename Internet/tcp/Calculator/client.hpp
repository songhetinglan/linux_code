#pragma once
#include <iostream>
#include <functional>
#include <string>
#include <random>
#include <memory>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "log.hpp"
#include "Inetaddr.hpp"
#include "Sock.hpp"

//缺点：
//1. 仅支持开始连接重连，若中途（执行_cb()时）断开连接，
//若有read会直接阻塞或者-1返回，重连措施一点用没有

//2. TCPclient 只负责“连接状态机”，不负责“重连后的业务恢复”，
//即_cb 是“连接成功后执行一次”。如果连接断开后重连成功，_cb 不会再次执行

using namespace mylog;

namespace demo
{
    using InetCallBack_t = std::function<void()>;

    static int default_sockfd = -1;
    static int default_retry_time = 2;
    static int default_retry_num = 5;

    enum
    {
        SUCCESS = 0,
        USAGE_ERR,
        SOCKET_ERR,

    };

    enum class CONNECT_STATUS
    {
        NEW,
        CONNECTING,
        CONNECTED,
        DISCONNECTED,
        CLOSE
    };

    std::string STATUSprint(CONNECT_STATUS val)
    {
        switch (val)
        {
        case CONNECT_STATUS::NEW:
            return "new";
        case CONNECT_STATUS::CONNECTING:
            return "connecting";
        case CONNECT_STATUS::CONNECTED:
            return "connected";
        case CONNECT_STATUS::DISCONNECTED:
            return "disconnected";
        case CONNECT_STATUS::CLOSE:
            return "close";
        default:
            return "unknown";
        }
    }

    int get_reconnect_time(int base_interval_ms)
    {
        // 每个线程独立维护一个引擎
        thread_local std::mt19937
            rng(std::random_device{}());
        std::uniform_int_distribution<int> dist(0, 500); // 0~500ms抖动

        int jitter = dist(rng);
        return base_interval_ms + jitter; // ms
    }

    class Connection
    {
    public:
        Connection(const ph::InetAddr &user,\
                   int seconds = default_retry_time, int retry_num = default_retry_num, bool flags = true)
            : _sock_ptr(std::make_shared<ph::TcpSocket>()), _client(user), _status(CONNECT_STATUS::NEW),
              _retry_interval(seconds), _max_retry_num(retry_num), _random(flags) {}
        std::string get_status() const { return STATUSprint(_status); }
        std::shared_ptr<ph::Socket> get_sock_ptr()const { return _sock_ptr; }
        CONNECT_STATUS get_status() { return _status; }
        void Connect()
        {
            _sock_ptr->CreatClientSock();
            if (_sock_ptr == nullptr)
            {
                LOG(loggrade::FATAL) << "socket creat error";
                exit(SOCKET_ERR);
            }

            _status = CONNECT_STATUS::CONNECTING;
            if(_client.get_flag() == false)
            {
                LOG(loggrade::WARNING) <<"InetAddr client is not init!";
                return;
            }
            int n = _sock_ptr->Connect(_client);
            if (n < 0)
            {
                LOG(loggrade::WARNING) << "connect error";

                // 1. close sockfd
                Close_connect();

                // 2. update _status
                _status = CONNECT_STATUS::DISCONNECTED;

                // 3. return
                return;
            }

            _status = CONNECT_STATUS::CONNECTED;
        }

        void Reconnect()
        {
            int reconnect_num = 0;
            while(true)
            {
                reconnect_num++;
                std::cout << "Reconnecting...(" << reconnect_num << "/" << _max_retry_num <<")\n";

                Connect();

                if(_status == CONNECT_STATUS::CONNECTED)
                {
                    break;
                }

                if(reconnect_num >= _max_retry_num)
                {
                    LOG(loggrade::ERROR) << "Reconnect failure";
                    _status = CONNECT_STATUS::CLOSE;
                    break;
                }


                usleep(_random ? get_reconnect_time(_retry_interval) * 1000 : _retry_interval * 1000000);
            }
        }

        void Close_connect()
        {
            if(_sock_ptr != nullptr)
            {
                _sock_ptr->Close();
                _status = CONNECT_STATUS::CLOSE;
            }
        }

        ~Connection() {}

    private:
        std::shared_ptr<ph::Socket> _sock_ptr;
        ph::InetAddr _client;
        CONNECT_STATUS _status;
        int _retry_interval; // 重连时间间隔基值/s
        int _max_retry_num;  // 最大重连次数
        bool _random;        // 重连时间是否随机抖动
    };

    class TCPclient
    {
    public:
        TCPclient(const ph::InetAddr &user)
            : _client(user), _cont(user){}
        
        std::shared_ptr<ph::Socket> get_sock_ptr() const { return _cont.get_sock_ptr(); }
        void Register(InetCallBack_t cb) { _cb = cb; }
        void Excute()
        {
            if(_cb == nullptr)
            {
                LOG(loggrade::WARNING) << "Your callback func is nullptr !";
                return;
            }
            while (true)
            {
                switch (_cont.get_status())
                {
                case CONNECT_STATUS::NEW:
                    _cont.Connect();
                    break;
                case CONNECT_STATUS::DISCONNECTED:
                    _cont.Reconnect();
                    break;
                case CONNECT_STATUS::CONNECTED:
                    _cb();
                    _cont.Close_connect();
                    return;
                case CONNECT_STATUS::CLOSE:
                    _cont.Close_connect();
                    return;
                default:
                    LOG(loggrade::ERROR) << "connect status error";
                    return;
                }
            }
        }
        ~TCPclient() {}

    private:
        ph::InetAddr _client;
        Connection _cont;
        InetCallBack_t _cb;
    };
};