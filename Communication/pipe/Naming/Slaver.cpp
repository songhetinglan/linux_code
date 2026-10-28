#include "pipe.hpp"

int main()
{
    Fifo fo;
    fo.Establish();
    fo.Open(ForRead);
    while (true)
    {
        std::string msgout;
        int n = fo.Recv(&msgout);
        if (n > 0)
        {
            std::cout <<"Recv: "<< msgout << std::endl;
        }
        else if (n == 0)
        {
            std::cout << "Send close, Read finish!" << std::endl;
            break;
        }
        else
        {
            std::cerr << "Recv error" << strerror(errno) << std::endl;
            exit(errno);
        }
    }
    fo.Delete();
    return 0;
}