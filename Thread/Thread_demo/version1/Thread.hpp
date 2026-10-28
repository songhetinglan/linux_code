#pragma once
#include <iostream>
#include <string>
#include <queue>
#include <functional>
#include <unistd.h>
#include <sys/syscall.h>

namespace demo
{
    enum class THREAD_STATUS
    {
        NEW,
        RUNNING,
        STOP,
        ZOMBLE,
        EXIT
    };
    std::string boolprint(bool val) { return val ? "ture" : "false"; }
    std::string STATUSprint(THREAD_STATUS val)
    {
        switch (val)
        {
        case THREAD_STATUS::NEW:
            return "new";
        case THREAD_STATUS::RUNNING:
            return "running";
        case THREAD_STATUS::STOP:
            return "stop";
        case THREAD_STATUS::ZOMBLE:
            return "zomble";
        case THREAD_STATUS::EXIT:
            return "exit";
        default:
            return "unknown";
        }
    }
    pid_t getTid()
    {
        return syscall(SYS_gettid);
    }
    static pid_t Thread_cnt = 1;
    using callback_t = std::function<void *(void *)>;
    class thread
    {
    public:
        thread(const callback_t &cb, void *usr_args)
            : _tid(0), _LWP(-1), _status(THREAD_STATUS::NEW), _cb(cb), _detached(false), _args(usr_args)
        {
            _name = "thread-" + std::to_string(Thread_cnt++);
        }
        void start()
        {
            int n = pthread_create(&_tid, nullptr, Runtine, this);
            if (n != 0)
            {
                std::cerr << "create failed! -" << n << std::endl;
                abort();
            }
            // 不能在Runtine中设置，因为新旧线程谁先跑无法保证，很可能影响detach()的设置
            // 即导致线程状态没来得及由NEW->RUNNING就触发detach()失败
            _status = THREAD_STATUS::RUNNING;
        }
        int detach()
        {
            if (!_detached)
            {
                if (_status == THREAD_STATUS::RUNNING||_status == THREAD_STATUS::STOP)
                {
                    int n = pthread_detach(_tid);
                    if (n != 0)
                    {
                        std::cerr << "detach failed! -" << n << std::endl;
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
                    std::cerr << "The thread is not running!" << std::endl;
                    return 2;
                }
            }
            else
            {
                std::cout << "The thread has already detach!" << std::endl;
                return 3;
            }
        }
        void stop()
        {
            if (_status == THREAD_STATUS::RUNNING)
                _status = THREAD_STATUS::STOP;
        }
        void restart()
        {
            if (_status == THREAD_STATUS::STOP)
                _status = THREAD_STATUS::RUNNING;
        }
        void cancel()
        {
            if(_status == THREAD_STATUS::RUNNING || _status == THREAD_STATUS::STOP)
            {
                int n = pthread_cancel(_tid);
                (void)n;
                if(_detached)
                    _status = THREAD_STATUS::EXIT;
                else
                    _status = THREAD_STATUS::ZOMBLE;
            }
        }
        std::pair<int, void *> join()
        {
            if(_detached)
            {
                std::cerr<<"The thread has already detached! wait error!"<<std::endl;
                return {1, nullptr};
            }
            int n = pthread_join(_tid, &_return_val);
            if (n == 0)
            {
                _status = THREAD_STATUS::EXIT;
            }
            else
            {
                std::cerr << "join_faild -" << n << std::endl;
            }
            return {n, _return_val};
        }
        void printinfo()
        {
            std::cout << "--------------------------------" << std::endl;
            std::cout << "name: " << _name << std::endl;
            std::cout << "tid: " << _tid << std::endl;
            std::cout << "LWP: " << _LWP << std::endl;
            std::cout << "status: " << STATUSprint(_status) << std::endl;
            std::cout << "detached: " << boolprint(_detached) << std::endl;
            std::cout << "--------------------------------" << std::endl;
        }
        ~thread()
        {
            if (!_detached && _tid != 0 && _status == THREAD_STATUS::ZOMBLE)
                join();
            else if (!_detached && _tid != 0 && _status != THREAD_STATUS::EXIT)
                detach();
        }

    private:
        static void *Runtine(void *args)
        {
            thread *self = static_cast<thread *>(args);
            self->_LWP = getTid();
            pthread_setname_np(self->_tid, self->_name.c_str());
            if (self->_status == THREAD_STATUS::RUNNING)
                self->_return_val = self->_cb(self->_args);
            if (!self->_detached)
                self->_status = THREAD_STATUS::ZOMBLE;
            else
                self->_status = THREAD_STATUS::EXIT;
            return self->_return_val;
        }
        std::string _name;
        pthread_t _tid;
        pid_t _LWP;
        THREAD_STATUS _status;
        callback_t _cb;
        bool _detached;
        void *_args;
        void *_return_val = nullptr;
    };
};