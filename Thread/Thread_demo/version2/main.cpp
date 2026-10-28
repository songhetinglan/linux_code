#include <iostream>
#include <vector>
#include <ctime>
#include <cstdlib>
#include "Thread.hpp"
#include "lock.hpp"
#include <unistd.h>

void threadRun()
{
    std::cout << "我是新线程, 我运行不会结束" << std::endl;
    while (1)
        sleep(1);
}

void test1()
{
    // 单个线程测试
    demo::thread t(threadRun);
    t.printinfo();
    std::cout << "After 3s, The thread will running!" << std::endl;
    sleep(3);
    t.start();
    // t.detach();
    sleep(2);
    t.printinfo();
    sleep(3);
    t.cancel();
    t.printinfo();
    sleep(2);
    int n = t.join();
    if (!n)
    {
        std::cout << "wait successful!" << std::endl;
        t.printinfo();
    }
}

void test2()
{
    // 多线程锁的测试
    srand((unsigned int)time(nullptr) ^ getpid());
    
    static int tickets = 10;
    static ph::mutex lock;
    class task
    {
    public:
        task(int num) : _num(num), _result(false)
        {
        }
        void excute()
        {
            //临界区
            {
                ph::mutexgraud autolock(lock);
                if (tickets >= _num)
                {
                    usleep(1000); // 模拟抢票过程
                    tickets -= _num;
                    _result = true;
                }
                else
                    _result = false;
            }
            print();
        }
        void print()
        {
            if (_result)
            {
                std::cout << "get " << _num << " tickets successful, the tickets' num are " << tickets << std::endl;
            }
            else
            {
                std::cout << "get " << _num << " tickets error, the tickets' num are " << tickets << std::endl;
            }
        }

    private:
        int _num;
        bool _result;
    };
    const int thread_num = 10;
    // 多个线程测试
    std::vector<demo::thread> threads;
    std::vector<task> tasks;

    // 创建任务
    for (int i = 0; i < thread_num; i++)
    {
        tasks.emplace_back(rand() % 3 + 1);
    }

    // 加载任务
    for (int i = 0; i < thread_num; i++)
    {
        threads.emplace_back([&tasks, i]()
                             { tasks[i].excute(); });
    }

    std::cout << "任务创建完毕, 2s后开始执行" << std::endl;
    sleep(2);

    // 执行任务
    for (auto &t : threads)
    {
        t.start();
    }

    // 回收线程
    for (auto &t : threads)
    {
        t.join();
    }

}

int main()
{
    test2();
    // test1();
    return 0;
}