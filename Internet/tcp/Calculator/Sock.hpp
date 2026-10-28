#pragma once
#include <iostream>
#include <string>
#include <memory>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "log.hpp"
#include "Inetaddr.hpp"

using namespace mylog;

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
    enum class TCP_SOCK_KIND
    {
        ERR,
        NEW,
        LISTEN,
        COMMUNICATION
    };
    class Socket
    {
    protected:
        Socket() {}
        virtual void CreatSock() = 0;
        virtual void BindSock(const std::string &ip, uint16_t port) = 0;
        virtual void ListenSock() = 0;

        ~Socket() = default;

    public:
        virtual ssize_t Recv(void *buff, size_t nbytes) = 0;
        virtual ssize_t Recv(std::string *outstr) = 0;
        virtual ssize_t Send(const void *buff, size_t nbytes) = 0;
        virtual ssize_t Send(const std::string &instr) = 0;
        virtual std::shared_ptr<Socket> Accepter() = 0;
        virtual int Connect(InetAddr &user) = 0;
        virtual InetAddr get_user() const = 0;
        virtual void Close() = 0;
        void CreatTcpServerSock(std::uint16_t port)
        {
            CreatSock();
            BindSock("0.0.0.0", port);
            ListenSock();
        }
        void CreatClientSock()
        {
            CreatSock();
        }
        void CreatUdpServerSock(uint16_t port)
        {
            CreatSock();
            BindSock("0.0.0.0", port);
        }

    private:
    };

    class TcpSocket : public Socket
    {
    public:
        TcpSocket() : _sockfd(-1), _kind(TCP_SOCK_KIND::ERR) {}
        TcpSocket(int sockfd, TCP_SOCK_KIND kind) : _sockfd(sockfd > 2 ? sockfd : -1),
                                                    _kind(kind) {}
        ~TcpSocket()
        {
            Close();
        }
        TCP_SOCK_KIND get_sock_kind() const { return _kind; }
        ssize_t Recv(void *buff, size_t nbytes) override
        {
            return _kind == TCP_SOCK_KIND::COMMUNICATION && buff != nullptr ? recv(_sockfd, buff, nbytes, 0) : -1;
        }

        ssize_t Send(const void *buff, size_t nbytes) override
        {
            return _kind == TCP_SOCK_KIND::COMMUNICATION && buff != nullptr ? send(_sockfd, buff, nbytes, 0) : -1;
        }

        ssize_t Send(const std::string &instr) override
        {
            return _kind == TCP_SOCK_KIND::COMMUNICATION ? send(_sockfd, instr.c_str(), instr.size(), 0) : -1;
        }
        ssize_t Recv(std::string *outstr)
        {
            if (_kind != TCP_SOCK_KIND::COMMUNICATION || outstr == nullptr)
                return -1;
            char buff[1024];
            ssize_t n = recv(_sockfd, buff, sizeof(buff) - 1, 0);
            if (n < 0)
            {
                LOG(loggrade::ERROR) << "recv error";
                return n;
            }
            buff[n] = '\0';
            *outstr += buff;
            return n;
        }

        std::shared_ptr<Socket> Accepter()
        {
            struct sockaddr_in usr;
            socklen_t len = sizeof(usr);
            int sockfd = accept(_sockfd, CONV(&usr), &len);
            if (sockfd < 0)
            {
                LOG(loggrade::WARNING) << "accept error";
                return nullptr;
            }
            _user = InetAddr(usr);
            return std::make_shared<TcpSocket>(sockfd, TCP_SOCK_KIND::COMMUNICATION);
        }

        InetAddr get_user() const override { return _user; }

        int Connect(InetAddr &user) override
        {
            if (_kind != TCP_SOCK_KIND::NEW)
            {
                LOG(loggrade::WARNING) << "The _sockfd is not new";
                return -1;
            }
            int n = connect(_sockfd, CONV(user.get_netaddr()), user.get_netlen());
            if (n == 0)
            {
                _kind = TCP_SOCK_KIND::COMMUNICATION;
            }
            return n;
        }

        void Close() override
        {
            if (_sockfd >= 0)
            {
                close(_sockfd);
                _sockfd = -1;
                _kind = TCP_SOCK_KIND::ERR;
            }
        }

    protected:
        void CreatSock() override
        {
            _sockfd = socket(AF_INET, SOCK_STREAM, 0);
            if (_sockfd == -1)
            {
                LOG(loggrade::FATAL) << "socket error\n";
                exit(SOCK_ERR);
            }
            _kind = TCP_SOCK_KIND::NEW;
        }

        void BindSock(const std::string &ip, uint16_t port) override
        {
            InetAddr host(ip, port);
            if (bind(_sockfd, CONV(host.get_netaddr()), host.get_netlen()) != 0)
            {
                LOG(loggrade::FATAL) << "bind error\n";
                exit(BIND_ERR);
            }
        }

        void ListenSock() override
        {
            if (listen(_sockfd, gbaglog) < 0)
            {
                LOG(loggrade::FATAL) << "listen error\n";
                exit(LISTEN_ERR);
            }
            _kind = TCP_SOCK_KIND::LISTEN;
        }

    private:
        int _sockfd;
        InetAddr _user;
        TCP_SOCK_KIND _kind;
    };

    class UdpSocket : public Socket
    {
    protected:
        UdpSocket() : _sockfd(-1) {}
        void CreatSock() override
        {
            _sockfd = socket(AF_INET, SOCK_DGRAM, 0);
            if (_sockfd == -1)
            {
                LOG(loggrade::FATAL) << "socket error\n";
                exit(SOCK_ERR);
            }
        }

        void BindSock(const std::string &ip, uint16_t port) override
        {
            InetAddr host(ip, port);
            if (bind(_sockfd, CONV(host.get_netaddr()), host.get_netlen()) != 0)
            {
                LOG(loggrade::FATAL) << "bind error\n";
                exit(BIND_ERR);
            }
        }

        void ListenSock() override
        {
            LOG(loggrade::WARNING) << "UDP does not support listen()";
        }

        std::shared_ptr<Socket> Accepter() override
        {
            LOG(loggrade::WARNING) << "UDP does not support accept()";
            return nullptr;
        }

        int Connect(InetAddr &user) override
        {
            LOG(loggrade::WARNING) << "UDP does not support accept()";
            return -1;
        }

    public:
        InetAddr get_user() const override { return _user; }
        ssize_t Recv(void *buff, size_t nbytes) override
        {
            if (buff == nullptr)
                return -1;

            struct sockaddr_in usr;
            socklen_t len = sizeof(usr);
            ssize_t n = recvfrom(_sockfd, buff, nbytes, 0, CONV(&usr), &len);
            _user = InetAddr(usr);
            return n;
        }
        ssize_t Recv(std::string *outstr) override
        {
            if (outstr == nullptr)
                return -1;

            struct sockaddr_in usr;
            socklen_t len = sizeof(usr);
            char buff[1024];
            socklen_t nbytes = sizeof(buff) - 1;
            ssize_t n = recvfrom(_sockfd, buff, nbytes, 0, CONV(&usr), &len);
            if (n < 0)
                return n;
            *outstr += buff;
            _user = InetAddr(usr);
            return n;
        }
        ssize_t Send(const std::string &instr) override
        {
            if (_user.get_flag() == false)
                return -1;
            return sendto(_sockfd, instr.c_str(), instr.size(), 0, CONV(_user.get_netaddr()), _user.get_netlen());
        }
        ssize_t Send(const void *buff, size_t nbytes) override
        {
            if (_user.get_flag() == false)
                return -1;
            return sendto(_sockfd, buff, nbytes, 0, CONV(_user.get_netaddr()), _user.get_netlen());
        }

        ssize_t Send(const void *buff, size_t nbytes, const std::string &ip, uint16_t port)
        {
            InetAddr temp(ip, port);
            return sendto(_sockfd, buff, nbytes, 0, CONV(temp.get_netaddr()), temp.get_netlen());
        }

        ssize_t Send(const std::string &instr, const std::string &ip, uint16_t port)
        {
            InetAddr temp(ip, port);
            return sendto(_sockfd, instr.c_str(), instr.size(), 0, CONV(temp.get_netaddr()), temp.get_netlen());
        }

        ssize_t Send(const std::string &buff, InetAddr &user)
        {
            return user.get_flag() == true ? sendto(_sockfd, buff.c_str(), buff.size(), 0, CONV(user.get_netaddr()), user.get_netlen()) : -1;
        }

        ssize_t Send(const void *buff, size_t nbytes, InetAddr &user)
        {
            return user.get_flag() == true ? sendto(_sockfd, buff, nbytes, 0, CONV(user.get_netaddr()), user.get_netlen()) : -1;
        }

        void Close() override
        {
            if (_sockfd >= 0)
            {
                close(_sockfd);
                _sockfd = -1;
            }
        }
        ~UdpSocket()
        {
            Close();
        };

    private:
        int _sockfd;
        InetAddr _user;
    };
};