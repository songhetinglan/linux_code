#include <iostream>
#include <cstdlib>
#include <ctime>
#include "blockqueue.hpp"
#include <unistd.h>

void *consumerruntine(void *args)
{
    demo::Blockqueue<int> *bq = static_cast<demo::Blockqueue<int> *>(args);
    while (true)
    {
        int out;
        bq->pop(&out);
        std::cout << "consumer working -> " << out << std::endl;
        //sleep(1);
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
        //sleep(1);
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


int main()
{
    test1();
    // test2();
    return 0;
}