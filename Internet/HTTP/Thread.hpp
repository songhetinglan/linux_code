#pragma once
#include <iostream>
#include <string>
#include "lock.hpp"
#include "log.hpp"
#include <functional>
#include <unistd.h>
#include <sys/syscall.h>

namespace demo
{
    using namespace mylog;
    enum class STATUS
    {
        NEW,
        RUNNING,
        STOP,
        ZOMBLE,
        EXIT
    };
    std::string boolprint(bool val) { return val ? "ture" : "false"; }
    std::string STATUSprint(STATUS val)
    {
        switch (val)
        {
        case STATUS::NEW:
            return "new";
        case STATUS::RUNNING:
            return "running";
        case STATUS::STOP:
            return "stop";
        case STATUS::ZOMBLE:
            return "zomble";
        case STATUS::EXIT:
            return "exit";
        default:
            return "unknown";
        }
    }
    pid_t getTid()
    {
        return syscall(SYS_gettid);
    }
    int __Thread_cnt = 1;
    ph::mutex lock;
    using callback_t = std::function<void()>;
    int getThread_cnt()
    {
        lock.lock();
        int m = __Thread_cnt++;
        lock.unlock();
        return m;
    }
    class thread
    {
    public:
        thread()
            : _tid(0), _LWP(-1), _status(STATUS::NEW), _cb(nullptr), _detached(false)
        {
            _name = "Slaver-" + std::to_string(getThread_cnt());
        }
        thread(callback_t cb)
            : _tid(0), _LWP(-1), _status(STATUS::NEW), _cb(cb), _detached(false)
        {
            _name = "Slaver-" + std::to_string(getThread_cnt());
        }
        void Register(callback_t cb) { _cb = cb; }
        std::string getname() { return _name; }
        void start()
        {
            if(_cb == nullptr)
            {
                LOG(loggrade::FATAL) << "_cb nullptr! -";
                abort();
            }
            int n = pthread_create(&_tid, nullptr, Runtine, this);
            if (n != 0)
            {
                LOG(loggrade::FATAL) << "create failed! -" << n << "\n";
                abort();
            }
            // 不能在Runtine中设置，因为新旧线程谁先跑无法保证，很可能影响detach()的设置
            // 即导致线程状态没来得及由NEW->RUNNING就触发detach()失败
            _status = STATUS::RUNNING;
        }
        int detach()
        {
            if (!_detached)
            {
                if (_status == STATUS::RUNNING || _status == STATUS::STOP)
                {
                    int n = pthread_detach(_tid);
                    if (n != 0)
                    {
                        LOG(loggrade::ERROR) << "detach failed! -" << n << "\n";
                        return 1;
                    }
                    else
                    {
                        _detached = true;
                        return 0;
                    }
                }
                else
                {
                    LOG(loggrade::WARNING) << "The thread is not running!\n";
                    return 2;
                }
            }
            else
            {
                LOG(loggrade::WARNING) << "The thread has already detach!\n";
                return 3;
            }
        }
        void stop()
        {
            if (_status == STATUS::RUNNING)
                _status = STATUS::STOP;
        }
        void restart()
        {
            if (_status == STATUS::STOP)
                _status = STATUS::RUNNING;
        }
        void cancel()
        {
            if (_status == STATUS::RUNNING || _status == STATUS::STOP)
            {
                int n = pthread_cancel(_tid);
                (void)n;
                if (_detached)
                    _status = STATUS::EXIT;
                else
                    _status = STATUS::ZOMBLE;
            }
        }
        int join()
        {
            if (_detached)
            {
                LOG(loggrade::WARNING) << "The thread has already detached! wait error!\n";
                return 1;
            }
            int n = pthread_join(_tid, nullptr);
            if (n == 0)
            {
                _status = STATUS::EXIT;
            }
            else
            {
                LOG(loggrade::ERROR) << "join_faild -" << n << "\n";
            }
            return n;
        }
        void printinfo()
        {
            LOG(loggrade::DEBUG) << "--------------------------------\n";
            LOG(loggrade::DEBUG) << "name: " << _name << "\n";
            LOG(loggrade::DEBUG) << "tid: " << _tid << "\n";
            LOG(loggrade::DEBUG) << "LWP: " << _LWP << "\n";
            LOG(loggrade::DEBUG) << "status: " << STATUSprint(_status) << "\n";
            LOG(loggrade::DEBUG) << "detached: " << boolprint(_detached) << "\n";
            LOG(loggrade::DEBUG) << "--------------------------------\n";
        }
        ~thread()
        {
            LOG(loggrade::INFO) << "thread Destruction";
        }

    private:
        static void *Runtine(void *args)
        {
            thread *self = static_cast<thread *>(args);
            self->_LWP = getTid();
            pthread_setname_np(self->_tid, self->_name.c_str());
            if (self->_status == STATUS::RUNNING)
                self->_cb();
            if (!self->_detached)
                self->_status = STATUS::ZOMBLE;
            else
                self->_status = STATUS::EXIT;
            return nullptr;
        }
        std::string _name;
        pthread_t _tid;
        pid_t _LWP;
        STATUS _status;
        callback_t _cb;
        bool _detached;
    };
};