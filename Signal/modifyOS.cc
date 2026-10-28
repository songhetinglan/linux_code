#include <iostream>
#include <queue>
#include <sys/wait.h>
#include <unistd.h>
#include <signal.h>
#include <cstdlib>
#include <ctime>

static const int gcounter = 3;
static int gpid = 1;

namespace ph
{

    class task_struct
    {
    public:
        ~task_struct() {}
        task_struct() : _pid(gpid++), _counter(gcounter) {}
        int getpid() { return _pid; }
        bool is_empty() { return _counter <= 0; }
        void desc() { --_counter; }
        void ResetCounter() { _counter = gcounter; }
        void run()
        {
            std::cout << "process " << _pid << " running..." << std::endl;
        }

    private:
        int _pid;
        int _counter;
    };
    std::queue<task_struct *> rtasks;
    std::queue<task_struct *> stasks;
};

ph::task_struct *current;

void _do_timer(int signo)
{
    if (current == nullptr)
    {
        if (ph::rtasks.empty())
        {
            std::cerr << "FATAL: No process available!" << std::endl;
            abort();
        }
        current = ph::rtasks.front();
        ph::rtasks.pop();
        ph::stasks.push(current);
        std::cout << "init current process: " << current->getpid() << std::endl;
    }
    current->desc();
    if (current->is_empty())
    {
        // 切换进程
        if (ph::rtasks.empty())
        {
            std::swap(ph::rtasks, ph::stasks);
        }

        current->ResetCounter();
        auto top = ph::rtasks.front();
        current = top;
        ph::stasks.push(top);
        std::cout << "current process pid: " << current->getpid() << std::endl;
        ph::rtasks.pop();
    }
    else
    {
        current->run();
    }

    alarm(1);
}

int main()
{
    alarm(1);
    ph::rtasks.push(new ph::task_struct());
    ph::rtasks.push(new ph::task_struct());
    ph::rtasks.push(new ph::task_struct());
    ph::rtasks.push(new ph::task_struct());
    ph::rtasks.push(new ph::task_struct());
    ph::rtasks.push(new ph::task_struct());
    signal(SIGALRM, _do_timer);

    for (;;)
        pause();

    return 0;
}