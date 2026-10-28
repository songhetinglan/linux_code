#pragma once
#include <iostream>
#include <queue>
#include <pthread.h>

namespace demo
{
    static const size_t gcapacity = 5;
    template <class T, class Container = std::deque<T>>
    class Blockqueue
    {
    public:
        Blockqueue(size_t cap = gcapacity) : _cap(cap),
        _sleep_con_num(0),_sleep_pro_num(0)
        {
            _low_num = _cap / 4;
            _high_num = _cap * 3 / 4;
            pthread_mutex_init(&_lock, nullptr);
            pthread_cond_init(&_con_cond, nullptr);
            pthread_cond_init(&_pro_cond, nullptr);
        }
        bool isfull() const { return _container.size() == _cap; }
        void push(T &in)
        {
            // 临界区
            {
                pthread_mutex_lock(&_lock);
                // 用while而不是if，为了增强鲁棒性，防止wait失败造成溢出问题
                while (isfull())
                {
                    // 唤醒信号过多，系统调用失败，伪唤醒
                    _sleep_pro_num++;
                    pthread_cond_wait(&_pro_cond, &_lock);
                    _sleep_pro_num--;
                }
                _container.push_back(in);
                if(_sleep_con_num > 0 && _container.size() >= _high_num)
                {
                    pthread_cond_signal(&_con_cond);
                }
                pthread_mutex_unlock(&_lock);
            }
        }
        void pop(T *out)
        {
            // 临界区
            {
                pthread_mutex_lock(&_lock);
                while (_container.empty())
                {
                    _sleep_con_num++;
                    pthread_cond_wait(&_con_cond, &_lock);
                    _sleep_con_num--;
                }
                *out = _container.front();
                _container.pop_front();
                if(_sleep_pro_num > 0 && _container.size() <= _low_num)
                {
                    pthread_cond_signal(&_pro_cond);
                }
                pthread_mutex_unlock(&_lock);
            }
        }
        ~Blockqueue()
        {
            pthread_mutex_destroy(&_lock);
            pthread_cond_destroy(&_con_cond);
            pthread_cond_destroy(&_pro_cond);
        }

    private:
        Container _container;
        size_t _cap;

        size_t _sleep_con_num;
        size_t _sleep_pro_num;

        size_t _low_num;
        size_t _high_num;

        pthread_mutex_t _lock;
        pthread_cond_t _con_cond;
        pthread_cond_t _pro_cond;
    };
};