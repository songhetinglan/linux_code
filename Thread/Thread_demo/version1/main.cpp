#include <iostream>
#include "Thread.hpp"
#include <unistd.h>

void *threadRun(void *args)
{
    std::cout << "我是新线程, 我运行不会结束" << std::endl;
    while(1) sleep(1);
    return nullptr;
}

void test1()
{
    // 单个线程测试
    demo::thread t(threadRun, nullptr);
    t.printinfo();
    std::cout << "After 3s, The thread will running!" << std::endl;
    sleep(3);
    t.start();
    //t.detach();
    sleep(2);
    t.printinfo();
    sleep(3);
    t.cancel();
    t.printinfo();
    sleep(2);
    auto res = t.join();
    int n = res.first;
    void *return_val = res.second;
    (void)return_val;
    if (!n)
    {
        std::cout << "wait successful!" << std::endl;
        t.printinfo();
    }
}

void test2()
{
    //多个线程测试

}

int main()
{
    //test2();
    test1();
    return 0;
}