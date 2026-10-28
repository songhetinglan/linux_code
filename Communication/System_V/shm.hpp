#include <iostream>
#include <unistd.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include<cassert>

#define PATHNAME "/opt"
#define PROJ 298

const int gsize = 128;//4096

class shm
{
public:
    shm(int size = gsize) : _shmid(-1), _size(size), _start_addr(nullptr), _creater(false)
    {
    }
    ~shm() { Delete(); }
    void Establish();
    int Getshmid()const { return _shmid; }
    void Getshm() { Gethelper(PATHNAME, PROJ, IPC_CREAT); }
    void* Getaddr(){ return _start_addr; }
    void PrintProperty();
    void Attach();
    void Delete();
    void Detach();

private:
    void Gethelper(const char *pathname, int num, int shmflg);
    int _shmid;
    int _size;
    void *_start_addr;
    bool _creater;
};

void shm::Establish()
{
    _creater = true;
    Gethelper(PATHNAME, PROJ, IPC_CREAT | IPC_EXCL | 0664);
}

void shm::Gethelper(const char *pathname, int num, int shmflg)
{

    key_t k = ftok(pathname, num);
    if (k < 0)
    {
        std::cerr << "ftok error" << std::endl;
        exit(errno);
    }
    _shmid = shmget(k, _size, shmflg);
    if (_shmid < 0)
    {
        std::cerr << "shmget error" << std::endl;
        exit(errno);
    }
    else
    {
        std::cout << "shmget successful" << std::endl;
    }
}

void shm::Delete()
{
    if (_creater && _shmid >= 0)
    {
        int n = shmctl(_shmid, IPC_RMID, nullptr);
        if (n < 0)
        {
            std::cerr << "Delete error" << strerror(errno) << std::endl;
            exit(3);
        }
        _shmid = -1;
    }
}

void shm::Attach()
{
    _start_addr = shmat(_shmid, nullptr, 0);
    if ((long long)_start_addr == -1)
    {
        std::cerr << "Attach error" << strerror(errno) << std::endl;
        Delete();
        exit(4);
    }
}

void shm::Detach()
{
    if (_start_addr != nullptr)
    {
        int n = shmdt(_start_addr);
        (void)n;
    }
}


void shm::PrintProperty()
{
    struct shmid_ds ds;
    if(_shmid >= 0)
    {
        int n = shmctl(_shmid, IPC_STAT, &ds);
        if(n < 0)
        {
            std::cerr<<"shmctl error";
            assert(false);
        }
        printf("shm_nattch : %ld\n", ds.shm_nattch);
        printf("shm_segsz : 0x%lx\n", ds.shm_segsz);
        printf("shm_key : 0x%x\n", ds.shm_perm.__key);
        printf("shm_mode : %d\n", ds.shm_perm.mode);
    }
}