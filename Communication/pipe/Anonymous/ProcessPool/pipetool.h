#pragma once
#include <iostream>
#include <cstdio>
#include<cstdlib>
#include<ctime>
#include<cassert>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <string>
#include <vector>
#include<unordered_map>
#include <functional>

using work_t = std::function<void()>;
using cb_t = std::function<void(int)>;

//ProcessNumber
const int PN = 5;

//子进程回调入口声明
void To_Task(int fd);

class ProcessPool
{
public:
    ProcessPool(const cb_t &cb = To_Task, const int ProcessNumber = PN)
    {
        CreatProcessPool(cb, ProcessNumber);
        srand((unsigned int)(time(nullptr) ^ getpid()));
    }
    ~ProcessPool() {}
    void debug();
    void Run(const std::vector<work_t>& worklist);
    int send(size_t number, size_t index);
    size_t SelectChannel();
    void RecyclingResources();
private:
    void CreatProcessPool(const cb_t &cb, const int ProcessNumber);
    class Channel
    {
    public:
        Channel(int wfd, pid_t cid)
            : _wfd(wfd), _cid(cid)
        {
            _c_name = "Channel:" + std::to_string(_cid);
        }
        ~Channel()
        {
        }
        std::string get_name() const { return _c_name; }
        int get_cid() const { return _cid; }
        int get_wfd()const { return _wfd; }
        void Close() { close(_wfd); }
        void printinfo() const;
        void Wait();

    private:
        int _wfd;
        pid_t _cid;
        std::string _c_name;
    };

private:
    std::vector<Channel> _channels;
    std::vector<work_t> _worklist;
};