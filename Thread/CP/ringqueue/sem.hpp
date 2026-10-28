#pragma once
#include<semaphore.h>

namespace ph
{
    class sem
    {
    public:
        sem(unsigned int value){ sem_init(&_sem, 0, value); }
        ~sem(){ sem_destroy(&_sem); }
        int p_wait() { return sem_wait(&_sem); }
        int v_post() { return sem_post(&_sem); }
    private:
        sem_t _sem;
    };
};