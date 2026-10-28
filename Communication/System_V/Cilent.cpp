#include"shm.hpp"

int main()
{
    shm in;
    in.Getshm();
    in.Attach();
    std::cout<<"connection successful"<<std::endl;
    char* addr = (char*)in.Getaddr();
    in.PrintProperty();
    while(true)
    {
        std::cout<<"Please enter@";
        std::cin>>*addr;     
    }
    in.Detach();
    return 0;
}