#include <iostream>
#include <functional>
#include <cstdlib>
#include <ctime>
#include <unistd.h>
#include "threadpool.hpp"
#include "task.hpp"

using namespace mylog;

int main()
{
    ENABLE_MONITOR_LOG_STRATEGY();
    srand((unsigned int)time(nullptr));
    std::unique_ptr<demo::threadpool<task>> pools = std::make_unique<demo::threadpool<task>>();
    int cnt = 10;
    while (cnt--)
    {
        int x = rand() % 5 + 1;
        usleep(1543);
        task t(rand() % 10 + 1, x);
        pools->push(t);
    }
    pools->start();

    sleep(3);
    pools->die();
    pools->wait();
    return 0;
}