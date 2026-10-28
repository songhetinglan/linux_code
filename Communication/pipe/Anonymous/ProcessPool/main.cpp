#include "pipetool.h"

void task1()
{
    std::cout << getpid() << ": 执行任务一" << std::endl;
    sleep(1);
}

void task2()
{
    std::cout << getpid() << ": 执行任务二" << std::endl;
    sleep(2);
}

void task3()
{
    std::cout << getpid() << ": 执行任务三" << std::endl;
    sleep(1);
}

void task4()
{
    std::cout << getpid() << ": 执行任务四" << std::endl;
}

void task5()
{
    std::cout << getpid() << ": 执行任务五" << std::endl;
    sleep(3);
}

void task6()
{
    std::cout << getpid() << ": 执行任务六" << std::endl;
    sleep(2);
}

void task7()
{
    std::cout << getpid() << ": 执行任务七" << std::endl;
    sleep(1);
}

void task8()
{
    std::cout << getpid() << ": 执行任务八" << std::endl;
    sleep(2);
}

void task9()
{
    std::cout << getpid() << ": 执行任务九" << std::endl;
    sleep(5);
}

void task10()
{
    std::cout << getpid() << ": 执行任务十" << std::endl;
}

std::vector<work_t> tasklist;

int main()
{
    // 1. 添加任务
    tasklist.push_back(task1);
    tasklist.push_back(task2);
    tasklist.push_back(task3);
    tasklist.push_back(task4);
    tasklist.push_back(task5);
    tasklist.push_back(task6);
    tasklist.push_back(task7);
    tasklist.push_back(task8);
    tasklist.push_back(task9);
    tasklist.push_back(task10);
    // 2.初始化进程池
    ProcessPool pp;
    // 3. 分配相应任务 by channels
    pp.Run(tasklist);

    // 4.回收所有资源
    pp.RecyclingResources();

    return 0;
}