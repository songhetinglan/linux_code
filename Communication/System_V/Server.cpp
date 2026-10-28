#include"shm.hpp"

int main()
{
    shm crt;
    crt.Establish();

    crt.Attach();
    crt.PrintProperty();
    sleep(3);
    int cnt = 20;
    while(cnt--)
    {
        char* addr = (char*)crt.Getaddr();
        std::cout<<addr<<std::endl;
        if(*addr == '0')
            break;
        sleep(1);
    }
    crt.Detach();
    crt.Delete();
    return 0;

}