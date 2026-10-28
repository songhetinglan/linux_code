#pragma once
#include <vector>
#include <queue>
#include <memory>
#include "lock.hpp"
#include "cond.hpp"
#include "Thread.hpp"
#include "log.hpp"
namespace demo
{
    using namespace mylog;

    const int defaultnum = 5;

    template <class T, class Container = std::deque<T>>
    class threadpool
    {
    public:
        typedef threadpool<T, Container> Self;

        static Self *getpoolptr(int num = defaultnum)
        {

            if (_inst == nullptr)
            { // 双if判断，提高效率同时保证线程安全
                // 临界区
                ph::mutexgraud temp(_inst_lock);
                if (_inst == nullptr)
                {
                    // first
                    _inst = new Self(num);
                    _inst->start();
                }
            }
            return _inst;
        }
        ~threadpool()
        {
            LOG(loggrade::INFO) << "threadpool destructor start";

            // 1. 停止接受新任务
            _is_running = false;

            // 2. 唤醒所有等待的线程
            {
                ph::mutexgraud temp(_lock);
                if (_sleep_thread > 0)
                    _cond.broadcast();
            }

            // 3. 等待所有线程退出
            for (auto &td : _slavers)
            {
                td.join();
            }

            LOG(loggrade::INFO) << "threadpool destructor end";
        }
        
        void start()
        {
            if (_is_running)
            {
                LOG(loggrade::WARNING) << "The threadpool is running!\n";
                return;
            }
            _is_running = true;
            for (auto &td : _slavers)
            {
                td.start();
            }
        }
        void push(T in)
        {
            { // 临界区
                ph::mutexgraud temp(_lock);
                _tasks.push_back(in);
                if (_sleep_thread > 0)
                {
                    _cond.signal();
                }
            }
        }
        void die()
        {
            ph::mutexgraud temp(_lock);
            // 1. 保证push不会再调用，is_running = false
            _is_running = false;
            // 2. 唤醒所有线程，执行任务
            if (_sleep_thread > 0)
                _cond.broadcast();
        }
        void wait()
        {
            for (auto &td : _slavers)
            {
                td.join();
            }
        }

        // 禁用拷贝，赋值
        Self &operator=(const Self &) = delete;
        threadpool(const Self &) = delete;

    private:
        threadpool(int num) : _is_running(false), _threadnum(num),
                              _sleep_thread(0)
        {
            for (int i = 0; i < _threadnum; ++i)
            {
                _slavers.emplace_back([this]()
                                      { this->handlertask(); });
            }
        }
        bool _is_running;
        int _threadnum;

        int _sleep_thread;

        ph::mutex _lock;
        ph::cond _cond;

        std::vector<thread> _slavers;
        Container _tasks;

        // add singleton
        static Self *_inst;
        static ph::mutex _inst_lock;

        void handlertask()
        {
            char name[32];
            pthread_getname_np(pthread_self(), name, sizeof(name));
            while (true)
            {

                _lock.lock();
                while (_tasks.empty() && _is_running)
                {
                    _sleep_thread++;
                    _cond.wait(_lock);
                    _sleep_thread--;
                }
                // is_running == false || _tasks.empty() == false
                if (!_is_running && _tasks.empty())
                {
                    // all tasks finished, exit
                    _lock.unlock();
                    break;
                }

                // 取任务本质是将任务由共有 -> 私有
                T task = _tasks.front();
                _tasks.pop_front();
                _lock.unlock();

                // 规定必须传lambda, 类则必须具备operator()(){...}
                task();
            }
            LOG(loggrade::INFO) << name << " quit...\n";
        }
    };

    template <class T, class Container>
    threadpool<T, Container> *threadpool<T, Container>::_inst = nullptr;
    template <class T, class Container>
    ph::mutex threadpool<T, Container>::_inst_lock;
};