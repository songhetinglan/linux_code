#include "pipe.hpp"

int main()
{
    Fifo wrte;
    wrte.Open(ForWrite);
    while(true)
    {
        std::cout<<"Input information@";
        std::string msgin;
        getline(std::cin, msgin);
        if(msgin == "0")
            break;
        else
            wrte.Send(msgin);
        

    }
    return 0;
}