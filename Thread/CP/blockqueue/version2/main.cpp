#include <iostream>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <memory>
#include "blockqueue.hpp"
#include "lock.hpp"
#include "cond.hpp"
#include "Thread.hpp"
#include "task.hpp"
#include <unistd.h>

void *consumerruntine(void *args)
{
    demo::Blockqueue<int> *bq = static_cast<demo::Blockqueue<int> *>(args);
    while (true)
    {
        int out;
        bq->pop(&out);
        std::cout << "consumer working -> " << out << std::endl;
        // sleep(1);
    }
}

void *productorruntine(void *args)
{
    demo::Blockqueue<int> *bq = static_cast<demo::Blockqueue<int> *>(args);
    int n = 10;
    while (true)
    {
        bq->push(n);
        n++;
        std::cout << "productor working-> " << n - 1 << std::endl;
        // sleep(1);
    }
}

void test1()
{
    // 单生产单消费
    pthread_t con_tid, pro_tid;
    demo::Blockqueue<int> bq;
    srand((unsigned int)time(nullptr));
    pthread_create(&con_tid, nullptr, consumerruntine, &bq);
    pthread_create(&pro_tid, nullptr, productorruntine, &bq);

    pthread_join(con_tid, nullptr);
    pthread_join(pro_tid, nullptr);
}

void test2()
{
    srand((unsigned int)time(nullptr) ^ getpid());
    // cpp风格
    std::unique_ptr<demo::Blockqueue<task>> bq_ptr = std::make_unique<demo::Blockqueue<task>>();

    demo::thread productor([&bq_ptr]() {
        int n = 10;
        while (true)
        {
            //创建任务
            int x = rand()%10 + 1;
            usleep(rand()%1000);
            int y = rand()% 10 + 1;

            //生产任务
            task t(x, y);
            bq_ptr->push(t);
            t._proprint();
            //sleep(1);
        } 
    });

    demo::thread consumer([&bq_ptr]() {
        while (true)
        {
            task t;
            //获取任务
            bq_ptr->pop(&t);

            //执行任务
            t();
            t._conprint();
            sleep(1);
        }
    });

    productor.start();
    consumer.start();

    consumer.join();
    productor.join();
}

int main()
{
    // test1();
    test2();
    return 0;
}