#include"myshell.h"

const int basesize = 1024;

int main(int argc, char*argv[], char* env[])
{
    myshell shell;
    while(1)
    {
        char command_line[basesize];
        
        //1. print uesr infornation
        shell.PrintCommand();
        fgets(command_line, basesize, stdin);

        //2. parse command
        shell.ParseCommand(command_line);

    }
    return 0;
}
