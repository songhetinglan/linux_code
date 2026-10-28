#include<iostream>
#include<signal.h>
#include<unistd.h>

void handler(int signo)
{
    std::cout<<"receive a signal: "<< signo <<", it does not kill me!"<<std::endl;
}

int main()
{
    for(int i = 31; i >= 1; i--)
    //int i = 11;
         sighandler_t oldhandler = signal(i, handler);
    while(true)
    {
        std::cout<<"hh, Nothing can not kill me! my pid:"<<getpid()<<std::endl;
        // int a = 3;
        // a/=0;
        // int* p = NULL;
        // *p = 100;
        sleep(1);
    }
    return 0;
}