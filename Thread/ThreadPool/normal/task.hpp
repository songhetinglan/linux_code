#pragma once
#include <iostream>
#include"log.hpp"

using namespace mylog;

class task
{
public:
    task(){}
    task(int x, int y) : _x(x), _y(y), _finish(false) {}
    void operator()(){ excute(); }
    void _conprint()
    {
        if (_finish)
            std::cout <<"consumer: "<< _x << " + " << _y << " = " << _result << std::endl;
        else
        {
            std::cout << " the task is not finish. " << std::endl;
        }
    }

    void _proprint()
    {
        std::cout <<"productor: "<< _x << " + " << _y << " = ?" << std::endl;
    }

private:
    int _x;
    int _y;
    bool _finish = false;
    int _result;
    void excute()
    {
        _result = _x + _y;
        _finish = true;
        LOG(loggrade::DEBUG) << "task result: " << _x << " + " << _y << " = " << _result <<"\n";
    }
};
