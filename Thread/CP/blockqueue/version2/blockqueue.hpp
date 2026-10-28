#pragma once
#include <queue>
#include "lock.hpp"
#include "cond.hpp"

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
        }
        bool isfull() const { return _container.size() == _cap; }
        void push(T &in)
        {
            // 临界区
            {
                ph::mutexgraud t(_lock);
                // 用while而不是if，为了增强鲁棒性，防止wait失败造成溢出问题
                while (isfull())
                {
                    // 唤醒信号过多，系统调用失败，伪唤醒
                    _sleep_pro_num++;
                    _pro_cond.wait(_lock);
                    _sleep_pro_num--;
                }
                _container.push_back(in);
                if(_sleep_con_num > 0 && _container.size() >= _high_num)
                {
                    _con_cond.signal();
                }
            }
        }
        void pop(T *out)
        {
            // 临界区
            {
                ph::mutexgraud t(_lock);
                while (_container.empty())
                {
                    _sleep_con_num++;
                    _con_cond.wait(_lock);
                    _sleep_con_num--;
                }
                *out = _container.front();
                _container.pop_front();
                if(_sleep_pro_num > 0 && _container.size() <= _low_num)
                {
                    _pro_cond.signal();
                }
            }
        }
        ~Blockqueue(){}

    private:
        Container _container;
        size_t _cap;

        size_t _sleep_con_num;
        size_t _sleep_pro_num;

        size_t _low_num;
        size_t _high_num;

        ph::mutex _lock;
        ph::cond _con_cond;
        ph::cond _pro_cond;
    };
};