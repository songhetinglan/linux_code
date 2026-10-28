#pragma once
#include <iostream>
#include <cstdlib>
#include <cstring>
#include <unistd.h>
#include <string>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>

#define ForRead 1
#define ForWrite 2

const std::string filename = "./fifo";

class Fifo
{
public:
    Fifo(const std::string &pipename = filename)
        : _pipename(pipename), _fd(-1)
    {
    }
    ~Fifo() {}
    void Establish();
    void Open(int mode);
    void Send(const std::string& msgin);
    int Recv(std::string* msgout);
    void Delete();

private:
    bool is_exist() const
    {
        // //bug
        // int n = open(_pipename.c_str(), O_RDONLY);
        // if (n < 0)
        // {
        //     errno = 0;
        //     return false;
        // }
        // else
        // {
        //     close(n);
        //     return true;
        // }
        struct stat st;
        int n = stat(_pipename.c_str(), &st);
        if (n == 0)
            return true;
        errno = 0;
        return false;
    }
    std::string _pipename;
    int _fd;
};

void Fifo::Establish()
{
    if (is_exist())
        return;
    int n = mkfifo(_pipename.c_str(), 0664);
    if (n < 0)
    {
        std::cerr << "mkfifo error!" << strerror(errno) << std::endl;
    }
    // else
    // {
    //     std::cout << "mkfifo successful!" << strerror(errno) << std::endl;
    // }
}

void Fifo::Delete()
{
    if (!is_exist())
        return;
    int n = unlink(_pipename.c_str());
    if (n < 0)
    {
        std::cerr << "unlink error!" << strerror(errno) << std::endl;
    }
}

void Fifo::Open(int mode)
{
    if (mode == ForRead)
    {
        _fd = open(_pipename.c_str(), O_RDONLY);
    }
    else if (mode == ForWrite)
    {
        _fd = open(_pipename.c_str(), O_WRONLY);
    }

    if (_fd < 0)
    {
        std::cerr << "open error!" << strerror(errno) << std::endl;
        exit(1);
    }
}

void Fifo::Send(const std::string& msgin)
{
    int n = write(_fd, msgin.c_str(), msgin.size());
    (void)n;
}

int Fifo::Recv(std::string* msgout)
{
    char buffer[1024] = "";
    int n = read(_fd, buffer, sizeof(buffer) - 1);
    if(n > 0)
    {
        buffer[n] = 0;
        *msgout = buffer;
    }
    return n;
}