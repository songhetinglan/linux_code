#pragma once
#include <iostream>
#include <string>
#include <cstdio>
#include <cstring>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <ctype.h>

int gargc = 0;
char* gargv[100];

class myshell
{
public:
    myshell()
    {
        _usrname = GetUserName();
        _hostname = GetHostName();
        _pwd = GetPwd();
    }
    ~myshell() = default;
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
    void PrintCommand()
    {
        //[%s@%s %s]$
        std::cout << '[' << _usrname << "@" << _hostname << ":" << _pwd << "]$ ";
        fflush(stdout);
    }

    void ParseCommand(const char *command_line)
    {
        gargc = 0;
        memset(gargv, 0, sizeof(gargv));
        gargv[gargc++] = strtok(command_line, " ");
        while(gargv[gargc++](str))
    }

private:
    std::string _usrname;
    std::string _hostname;
    std::string _pwd;
};
