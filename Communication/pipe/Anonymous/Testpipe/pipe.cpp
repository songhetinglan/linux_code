#include<iostream>
#include<unistd.h>
#include<cstdlib>
#include<sys/wait.h>
#include<cstring>
using namespace std;

int main()
{
    int pipefd[2];
    int rid = pipe(pipefd);
    if(rid < 0)
    {
        perror("pipe error");
        exit(1);
    }

    int id = fork();
    if(id < 0)
    {
        perror("fork error");
        exit(2);
    }
    else if(!id)
    {
        //child
        close(pipefd[0]);
        char buff[1024];
        int cnt = 10;
        while(cnt--)
        {
            snprintf(buff,sizeof(buff) - 1, "c->f#  %s  %d",\
             "Hello World!", cnt);
            write(pipefd[1], buff, strlen(buff));
            sleep(1);
        }
        close(pipefd[1]);
    }
    else
    {
        close(pipefd[1]);
        while(true)
        {
            char buff[1024];
            ssize_t read_ret = read(pipefd[0], buff, sizeof(buff) - 1);
            if(read_ret < 0)
            {
                cout<<"read error"<<endl;
                break;
            }
            else if(read_ret == 0)
            {
                cout<<"read file EOF"<<endl;
                break;
            }
            else
            {
                //close(pipefd[0]);
                buff[read_ret] = '\0';
                cout<<buff<<endl;
            }
        }
        close(pipefd[0]);
        int status = 0;
        pid_t m = waitpid(id, &status, 0);
        (void)m;//防止编译器告警
        cout<<"wait successful!"<<endl;
        cout<<"the exit_number is "<< ((status>>8)&0xff) <<endl;
        cout<<"the exit_sign is "<< ((status)&0x7f) <<endl;
    }

    return 0;
}