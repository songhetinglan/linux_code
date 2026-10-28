#pragma once
#include "sem.hpp"
#include "lock.hpp"

namespace demo
{
    const size_t capacity = 10;
    //维持3种关系
    //生产者之间：互斥->ph::mutex();
    //消费者之间：互斥->ph::mutex();
    //生产者和消费者之间：互斥加同步->ph::sem();
    template<class T>
    class ringqueue
    {
    public:
        ringqueue(size_t cap = capacity) :_cap(cap), _rq(_cap),
        _pro_pos(0), _con_pos(0),
        _blank(_cap), _data(0)
        {}
        void push(T& in)
        {
            //预定资源
            _blank.p_wait();
            {//critical section
                ph::mutexgraud temp(_pro_lock);
                _rq[_pro_pos++] = in;
                _pro_pos %= _cap;
            }
            _data.v_post();
        }
        void pop(T* out)
        {
            //预定资源
            _data.p_wait();
            {//critical section
                ph::mutexgraud temp(_con_lock);
                *out = _rq[_con_pos++];
                _con_pos %= _cap;
            }
            _blank.v_post();
        }
        ~ringqueue(){}
    private:
        size_t _cap;
        std::vector<T> _rq;

        size_t _pro_pos;
        size_t _con_pos;   //index

        ph::sem _blank;//空格子信号量
        ph::sem _data;//有效数据信号量

        ph::mutex _pro_lock;
        ph::mutex _con_lock;
    };
};