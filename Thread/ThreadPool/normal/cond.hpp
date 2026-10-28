#pragma once
#include<pthread.h>
#include "lock.hpp"

namespace ph
{
    class cond
    {
    public:
        cond(){ pthread_cond_init(&_cond, nullptr); }
        int wait(mutex& lock){ return pthread_cond_wait(&_cond, lock.getptr());}
        int signal(){ return pthread_cond_signal(&_cond); }
        int broadcast() { return pthread_cond_broadcast(&_cond); } 
        ~cond(){ pthread_cond_destroy(&_cond); }
    private:
        pthread_cond_t _cond;
    };
};