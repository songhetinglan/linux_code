#include <iostream>
#include <cstdlib>
#include <ctime>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>

void Waitchild(int signo)
{
    int status = 0;
    while (1)
    {
        int id = waitpid(-1, &status, WNOHANG);
        if (id <= 0)
            break;
        std::cout << "wait " << id << " successful! " << std::endl;
        std::cout << "exit code: " << ((status >> 8) & 0xff) << "; exit signal: " << (status & 0x7f) << std::endl;
    }
}

int main()
{
    signal(SIGCHLD, SIG_IGN); // 用户指定忽略
    // signal(SIGCHLD, Waitchild);
    srand((unsigned int)time(nullptr));

    // creat child process
    for (int i = 1; i <= 5; ++i)
    {
        pid_t rid = fork();
        if (rid == 0)
        {
            sleep(4);
            int size = rand() % 5 + 1;
            if (i == size)
                sleep(10);
            std::cout << "pid: " << getpid() << " work finish! exit! " << std::endl;
            exit(2);
        }
    }

    // my task
    while (1)
    {
        std::cout << "my pid is" << getpid() << ". I'm doing my work" << std::endl;
        sleep(1);
    }
    return 0;
}