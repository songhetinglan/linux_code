#pragma once
#include<pthread.h>

namespace ph
{
    class mutex
    {
    public:
        mutex()
        {
            int n = pthread_mutex_init(&_lock, nullptr);
            (void)n;
        }
        int lock() { return pthread_mutex_lock(&_lock); }
        int unlock() { return pthread_mutex_unlock(&_lock); }
        pthread_mutex_t* getptr(){ return &_lock; }
        ~mutex()
        {
            int n = pthread_mutex_destroy(&_lock);
            (void)n;
        }
    private:
        pthread_mutex_t _lock;
    };

    //RAII风格
    class mutexgraud
    {
    public:
        mutexgraud(mutex& lock):_lock_ref(lock){ _lock_ref.lock(); }
        ~mutexgraud(){  _lock_ref.unlock(); }
    private:
        mutex& _lock_ref;
    };
};
