#pragma once
#include "protocol.hpp"


//using dynamic_t = std::function<void(ph::Request &, ph::Response &)>;
void Login(ph::Request & req, ph::Response &res)
{
    std::cout << "func: Login is calling..." << std::endl;
    req.Debugprint();
    std::cout << req.get_args();
}