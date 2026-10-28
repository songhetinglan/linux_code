#include<iostream>
#include<memory>
#include<vector>
#include<cstdlib>
#include<ctime>
#include"ringqueue.hpp"
#include"Thread.hpp"
#include"task.hpp"
#include<unistd.h>

void test()
{
    std::unique_ptr<demo::ringqueue<task>> rq_ptr = std::make_unique<demo::ringqueue<task>>();
    srand((unsigned int)time(nullptr));   
    //创建多线程
    std::vector<demo::thread> productors;
    std::vector<demo::thread> consumers;
    size_t pro_number = 5;
    size_t con_number = 3;

    for(int i = 0; i < pro_number; i++)
    {
        productors.emplace_back([&rq_ptr](){
            while(true)
            {
                int x = rand()%10 + 1;
                usleep(rand()%1000 + 100);
                int y = rand()%10 + 1;
                task t(x, y);
                rq_ptr->push(t);
                t._proprint();
            }
        });
    }

    for(int i = 0; i < con_number; i++)
    {
        consumers.emplace_back([&rq_ptr](){
            while(true)
            {
                task t;
                rq_ptr->pop(&t);
                t();
                t._conprint();
                sleep(1);
            }
        });
    }

    //运行线程
    for(auto& th : productors)  th.start();
    for(auto& th : consumers)   th.start();

    //等待线程
    for(auto& th : productors)  th.join();
    for(auto& th : consumers)   th.join();
}

int main()
{
    test();
    return 0;
}