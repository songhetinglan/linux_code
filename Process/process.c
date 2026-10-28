#include<stdio.h>
#include<unistd.h>

int main()
{
    printf("我是父进程, id = %d\n", getpid());
    int id = fork();
    if(id>0)
        printf("我是fork()后的父进程, id=%d\n", getpid());
    else if(id==0)
        printf("我是fork()后的子进程, id=%d, ppid=%d\n ", getpid(),getppid());
    else
        return 1;
    return 0;
}
