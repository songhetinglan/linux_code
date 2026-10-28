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
    int cnt = 10;
    while (cnt--)
    {
        int x = rand() % 5 + 1;
        usleep(1543);
        task t(rand() % 10 + 1, x);
        demo::threadpool<task>::getpoolptr()->push(t);
    }

    sleep(3);
    demo::threadpool<task>::getpoolptr()->die();
    demo::threadpool<task>::getpoolptr()->wait();
    return 0;
}