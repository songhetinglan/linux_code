#pragma once
#include <iostream>
#include <string>
#include <vector>
#include "Inetaddr.hpp"
#include "log.hpp"

using namespace mylog;

namespace ph
{
    class usrlist
    {
    public:
        std::vector<InetAddr> &get_all(){ return _usrs; }
        bool finduser(const InetAddr &user)const
        {
            for (auto &u : _usrs)
            {
                if (u == user)
                    return true;
            }
            return false;
        }
        void adduser(const InetAddr &user)
        {
            if (!finduser(user))
                _usrs.push_back(user);
        }
        void deluser(const InetAddr &user)
        {
            auto it = _usrs.begin();
            while (it != _usrs.end())
            {
                if (*it == user)
                {
                    _usrs.erase(it);
                    break;
                }
                it++;
            }
        }
        void moduser(const InetAddr &olduser, const InetAddr& newuser)
        {
            auto it = _usrs.begin();
            while (it != _usrs.end())
            {
                if (*it == olduser)
                {
                    *it = newuser;
                    break;
                }
                it++;
            }
        }

    private:
        std::vector<InetAddr> _usrs;
    };
};