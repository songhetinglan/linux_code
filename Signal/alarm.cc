#include<iostream>
#include<signal.h>
#include<unistd.h>
int main()
{
    int seconds = 0;
    std::cin>>seconds;
    unsigned int n = alarm(seconds);
    while(true)
    {
        std::cout<<"I am sleeping..."<<std::endl;
        sleep(1);
    }
    return 0;
}