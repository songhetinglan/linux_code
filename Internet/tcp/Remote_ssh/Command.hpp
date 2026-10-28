#pragma once
#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <cstdio>
#include <cstring>
#include <unistd.h>
#include "log.hpp"

using namespace mylog;
static std::string default_path = "./Safecmd.txt";

namespace ph
{
    class Command
    {
    public:
        Command(const std::string &path = default_path)
            : _whlist_path(path) { safe_cmd_init(); }
        ~Command() {}
        bool is_safe(const std::string &info)
        {
            for (auto &e : _white_list)
            {
                if (e == info)
                {
                    return true;
                }
            }
            return false;
        }

        const char *GetUserName()
        {
            const char *name = getenv("USER");
            if (name == nullptr)
                return "None";
            return name;
        }
        const char *GetHostName()
        {
            const char *name = getenv("HOSTNAME");
            if (name == nullptr)
                return "None";
            return name;
        }
        std::string GetPwd()
        {
            const char *pwd = getenv("PWD");
            if (pwd == nullptr)
                return std::string("None");
            if (strcmp(pwd, "/") == 0)
            {
                return std::string(pwd);
            }
            std::string tmp(pwd);
            auto pos = tmp.rfind('/');
            if (pos != std::string::npos)
            {
                return tmp.substr(pos + 1);
            }
            return std::string(pwd);
        }

        std::string CommandTips()
        {
            std::ostringstream oss;
            oss << '[' << GetUserName() << "@" << GetHostName() << ":" << GetPwd() << "]$ ";
            return oss.str();
        }

        std::string Excute(const std::string &information)
        {
            FILE *fp = popen(information.c_str(), "r");
            if (fp == nullptr)
            {
                return "excute error\n";
            }
            if (!is_safe(information))
            {
                pclose(fp);
                return "danger cmd";
            }
            char outbuffer[1024];
            std::string result;
            while (fgets(outbuffer, sizeof(outbuffer), fp))
            {
                result += outbuffer;
            }
            pclose(fp);
            return result;
        }

    private:
        std::string _whlist_path;
        std::vector<std::string> _white_list;
        void safe_cmd_init()
        {
            if (_whlist_path.size() == 0)
            {
                LOG(loggrade::WARNING) << "path not init";
                return;
            }
            std::fstream in(_whlist_path);

            if (!in.is_open())
            {
                LOG(loggrade::FATAL) << "open " << _whlist_path << "failure!";
                exit(6);
            }
            std::string line;
            while (std::getline(in, line))
            {
                LOG(loggrade::INFO) << "load " << line << " success!";

                _white_list.emplace_back(line);
            }
            in.close();
            LOG(loggrade::INFO) << "load done....";
        }
    };
};