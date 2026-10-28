#include<iostream>
#include<unistd.h>
#include<pthread.h>
#include<signal.h>

void handler(int signo)
{
    std::cout<<"receive "<<signo<<" signal"<<std::endl;
}

void* threadRun(void* args)
{
    signal(SIGINT, handler);
    while(1)
    {
        std::cout<<"pid: "<<getpid()<<". new thread running..."<<std::endl;
        sleep(1);
    }
}

int main()
{
    pthread_t tid = 0;
    int n = pthread_create(&tid, nullptr, threadRun, nullptr);
    (void)n;

    while(1)
    {
        std::cout<<"pid: "<<getpid()<<". main thread running..."<<std::endl;
        sleep(1);
    }
    return 0;
}