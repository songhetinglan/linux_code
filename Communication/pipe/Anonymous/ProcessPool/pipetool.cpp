#include "pipetool.h"

enum
{
    OK = 0,
    PIPE_ERROR,
    FORK_ERROR,
    READ_ERROR,
    CALC_ERROR
};

void ProcessPool::debug()
{
    for (const auto &e : _channels)
    {
        std::cout << "Establish " << e.get_name() << " successful!" << std::endl;
        sleep(1);
    }
}

void ProcessPool::CreatProcessPool(const cb_t &cb, const int ProcessNumber)
{
    {
        // 建立多进程
        for (int i = 0; i < ProcessNumber; ++i)
        {
            int pipefd[2] = {0};
            int n = pipe(pipefd);
            if (n < 0)
            {
                std::cerr << "pipe error!" << std::endl;
                exit(PIPE_ERROR);
            }
            else
            {
                int id = fork();
                if (id < 0)
                {
                    std::cerr << "fork error!" << std::endl;
                    exit(FORK_ERROR);
                }
                else if (id == 0)
                {
                    //close histroy pipe write
                    if(_channels.size())
                    {
                        for(auto& channel: _channels)
                        {
                            channel.Close();
                        }
                    }
                    // read
                    close(pipefd[1]);
                    cb(pipefd[0]);
                    exit(OK);
                }
                else
                {
                    close(pipefd[0]);
                    // channels.push_back({ pipefd[1], id });
                    _channels.emplace_back(pipefd[1], id);
                }
            }
        }
    }
}

int ProcessPool::send(size_t number, size_t index)
{
    // 检验合法性
    if (number >= _channels.size())
    {
        std::cerr << "send::channel number select false!" << std::endl;
        return 1;
    }
    if (index >= _worklist.size())
    {
        std::cerr << "send::taskindex select false!" << std::endl;
        return 2;
    }
    // 正式发送信息，规定按任务字节读写
    ssize_t n = write(_channels[number].get_wfd(), &_worklist[index], sizeof(work_t));
    if (n == sizeof(work_t))
    {
        return 0;
    }
    else if (n < 0)
    {
        return 3;
    }
    else if (n != sizeof(work_t))
    {
        return -1;
    }
    return -2;
}
size_t ProcessPool::SelectChannel()
{
    // 轮询选择管道
    static size_t num = 0;
    size_t ret = num;
    (++num) %= _channels.size();
    return ret;
}

void ProcessPool::Run(const std::vector<work_t>& worklist)
{
    // 实验角度

    // //debug code
    // std::cout<<"tasklist.size() is "<<tasklist.size()<<std::endl;
    // sleep(50);
    _worklist = worklist;
    size_t tasknumber = _worklist.size();
    int Abnormal_cnt = 0;
    std::unordered_map<int, bool> um;
    while (tasknumber)
    {
        size_t channel_node = SelectChannel();

        size_t taskindex = rand() % _worklist.size();
        if(um[taskindex])  continue;
        else  um[taskindex] = true;

        // 发送任务至相应进程
        int flag = send(channel_node, taskindex);
        if (flag == 0)
        {
            std::cout << "send " << taskindex << " to "\
            << _channels[channel_node].get_cid() << \
            " successful!" << std::endl;
            sleep(1);
            tasknumber--;
        }
        else if (flag == 1 || flag == 2)
        {
            // 参数选择错误
            continue;
            ++Abnormal_cnt;
        }
        else if (flag == 3)
        {
            // 当前管道写入失败, 重进循环换管道
            perror("write");
            continue;
        }
        else
        {
            std::cout << flag << std::endl;
            std::cerr << "unknown error" << std::endl;
            assert(false);
        }
        if (Abnormal_cnt > 5)
            break;
    }
    if (tasknumber > 0)
    {
        std::cerr << "Too many errors in parameter calculation."
                  << std::endl;
        exit(CALC_ERROR);
    }
}

// 子进程的回调入口
void To_Task(int fd)
{
    // //debug_code
    //  std::cout<<"Debug task"<<std::endl;
    //  sleep(5);

    // Master Slaver
    while (true)
    {
        // 规定任务字节读取
        work_t task;
        ssize_t num = read(fd, &task, sizeof(work_t));
        if (num == sizeof(work_t))
        {
            task();
        }
        else if (num == 0)
        {
            std::cout << "process: "<< getpid()<< " work finish!" << std::endl;
            sleep(1);
            break;
        }
        else if (num < 0)
        {
            std::cerr << "read error!" << std::endl;
            exit(READ_ERROR);
        }
        else
        {
            std::cerr << "unknown error!" << std::endl;
            assert(false);
        }
    }
}
void ProcessPool::RecyclingResources()
{
    for(auto& channel: _channels)
    {
        channel.Close();
        channel.Wait();
    }
}

void ProcessPool::Channel::Wait()
{
    int status = 0;
    waitpid(_cid, &status, 0);
    std::cout<<"wait "<<_cid<<" successful! "<<std::endl;
    std::cout<<"the exitnumber is "<<((status>>8)&0xff)<<std::endl;
    std::cout<<"the exitsign is "<< (status&0x7f) <<std::endl;
}
