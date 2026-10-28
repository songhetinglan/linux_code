#include<iostream>
#include<fstream>
#include<unistd.h>

void test1()
{
    int i = 0;
    std::cin>>i;
    std::cout<< i <<std::endl;
    std::cout<<std::cin.good()<<" "<<std::cin.eof()<<" ";
    std::cout<<std::cin.fail()<<" "<<std::cin.bad()<<std::endl;
    if(std::cin.fail())
    {
        std::cin.clear();
        char ch = std::cin.peek();
        while(!(ch >='0' && ch <='9'))
        {
            ch = std::cin.get();
            ch = std::cin.peek();
        }
    }
    std::cin >> i;
    std::cout<< i <<std::endl;
    std::cout<<std::cin.good()<<" "<<std::cin.eof()<<" ";
    std::cout<<std::cin.fail()<<" "<<std::cin.bad()<<std::endl;
}

void test2(std::ostream &os)
{
    os<< "hello world\n";
    os<<std::nounitbuf;
    sleep(5);

    os<<"hehe\n";
    //os<<std::endl;
    os<<std::flush;

    os << "hello cpp\n";
    int i;
    std::cin>>i;
    std::cin.tie(nullptr);
    std::cin.tie(&std::cout);
    
    os<< "hello linux\n";

    sleep(5);
}

int main()
{
    //test1();
    std::ofstream ofs("log.txt");
    if(!ofs.is_open())
        abort();
    ofs << std::unitbuf;
    std::cin.tie(&ofs);
    test2(ofs);
    ofs.close();

    return 0;
}