#include <iostream>
#include <string>
#include "log.hpp"
#include <unistd.h>
using namespace mylog;

void test1()
{
    while (true)
    {
        std::cout << getcurrenttime() << std::endl;
        sleep(1);
    }
}

void test2()
{

    ENABLE_MONITOR_LOG_STRATEGY();
    LOG(loggrade::DEBUG) << "hello world\n"; //<<std::endl;
    // 该版本log不支持诸如std::endl函数

    ENABLE_FILE_LEVEL_LOG_STRATEGY_DEFAULT();
    LOG(loggrade::FATAL) << "hello world\n"; //<<std::endl;
    LOG(loggrade::DEBUG) << "hello world\n"; //<<std::endl;
    LOG(loggrade::DEBUG) << "hello world\n"; //<<std::endl;
    LOG(loggrade::WARNING) << "hello world\n"; //<<std::endl;
    LOG(loggrade::INFO) << "hello world\n"; //<<std::endl;
    LOG(loggrade::ERROR) << "hello world\n"; //<<std::endl;
    LOG(loggrade::ERROR) << "hello world\n"; //<<std::endl;
    LOG(loggrade::DEBUG) << "hello world\n"; //<<std::endl;
    LOG(loggrade::FATAL) << "hello world\n"; //<<std::endl;
}

int main()
{
    test2();
    return 0;
}