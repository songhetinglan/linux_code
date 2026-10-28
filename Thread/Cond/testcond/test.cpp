#include<iostream>
#include<string>
#include<vector>
#include<unistd.h>
#include<pthread.h>

pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t cond = PTHREAD_COND_INITIALIZER;

void* runtine(void* args)
{
    std::string name = static_cast<const char*> (args);
    int n = 2;
    while(n--)
    {
        //临界区
        {
            pthread_mutex_lock(&lock);
            std::cout<<"my name is "<< name <<std::endl;
            pthread_cond_wait(&cond, &lock);
            pthread_mutex_unlock(&lock);
        }
    }
    return args;
}

const int threadnum = 5;

int main()
{
    std::vector<pthread_t> threads;
    for(int i = 0; i < threadnum; i++)
    {
        pthread_t tid;
        char* node = new char[64];
        snprintf(node, sizeof(char)* 64, "thread-%d", i + 1);
        pthread_create(&tid, nullptr, runtine, node);
        threads.emplace_back(tid);
    }

    int n = 10;//n*threadnum
    while(n--)
    {
        usleep(1000);
        pthread_cond_signal(&cond);
    }

    for(auto& ret: threads)
    {
        void* return_val = nullptr;
        int m = pthread_join(ret, &return_val);
        if(m == 0 && return_val != nullptr)
        {
            delete[] return_val;
            return_val = nullptr;
        }
    }
    return 0;
}