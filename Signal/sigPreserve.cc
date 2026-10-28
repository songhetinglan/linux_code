#include <iostream>
#include <unistd.h>
#include <signal.h>

void printpending(const sigset_t &set)
{
    for (int i = 31; i > 0; i--)
    {
        if (sigismember(&set, i))
            std::cout << "1";
        else
            std::cout << "0";
    }
    std::cout << std::endl;
}

void handler(int signo)
{
    std::cout << "-----entry handler-------" << std::endl;
    std::cout << "receive " << signo << " signal" << std::endl;
    sigset_t set;
    int n = sigemptyset(&set);
    (void)n;
    n = sigpending(&set);
    (void)n;
    printpending(set);
    std::cout << "after 5s, the process will exit" << std::endl;
    std::cout << "-----leave handler------" << std::endl;

    unsigned int m = alarm(5);
    (void)m;
}

int main()
{
    std::cout << "my pid: " << getpid() << std::endl;

    // 1.自定义2号信号的流程
    sighandler_t old_treat = signal(2, handler);
    (void)old_treat;

    // 2.屏蔽2号信号，设置20s冷静期
    int cnt = 20;
    sigset_t set, old_set;
    sigemptyset(&set);
    sigemptyset(&old_set);
    sigaddset(&set, 2);
    sigprocmask(SIG_BLOCK, &set, &old_set);

    // 3.获取进程pending信号集
    while (true)
    {
        sigset_t pending;
        sigpending(&pending);
        printpending(pending);
        sleep(1);
        if (!cnt--)
        {
            // 20s 到达， 解除2号信号屏蔽
            sigprocmask(SIG_SETMASK, &old_set, nullptr);
        }
    }

    return 0;
}