#include<iostream>
#include<vector>
#include<string>
#include<cstdio>
#include<cstdlib>
#include<unistd.h>
#include<pthread.h>

const int threadnum = 5;

//多线程共享进程地址空间，gval所有线程均可修改
int gval = 0;

void Printname(const std::string& name)
{
    printf("name: %s, tid: 0x%lx\n", name.c_str(), pthread_self());
}

//如果多线程调用，会引起函数重入现象
void* thread_run(void* arg)
{
    if(!arg)
    {
        std::cerr<<"error arg, belonging to thread_run"<<std::endl;
        abort();
    }
    std::string name = static_cast<const char*> (arg);
    delete[] arg;
    Printname(name);
    while(true)
    {
        //std::cout<<"new thread is running..."<<std::endl;
        gval++;
        sleep(1);
    }

}

int main()
{
    //1. 创建多线程
    std::vector<pthread_t> _tid;
    _tid.resize(threadnum);
    for(int i = 0; i < threadnum; i++)
    {
        char* name = new char[64];
        sprintf(name, "thread-%d", i + 1);
        int n = pthread_create(&_tid[i], nullptr, thread_run, name);
        (void)n;
        //sleep(1);
    }
    std::cout<<"print tid node: "<<std::endl;
    std::cout<<"--------------------------"<<std::endl;
    for(int i = 0; i < _tid.size(); i++)
    {
        printf("%d thread, it's tid: 0x%lx\n", i + 1,  _tid[i]);
    }
    std::cout<<"-------------------------"<<std::endl;
    while(true)
    {
        //std::cout<<"main thread is running..."<<std::endl;
        std::cout<<"the gval is "<<gval<<" and the addr is "<<(void*)&gval<<std::endl;
        sleep(1);
    }
    return 0;
}