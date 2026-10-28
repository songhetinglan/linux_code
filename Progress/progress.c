#include<stdio.h>
#include<stdlib.h>
#include<time.h>
#include<string.h>
#include<unistd.h>
#define NUM 101
#define STYLE '#'
//void process_v1()
//{
//    char arr[NUM] = { 0 };
//    const char* lable = "|/-\\";
//    int cnt = 0,len = strlen(lable);
//    while(cnt<=100)
//    {
//        printf("[%-100s][%-3d%%][%c]\r",arr,cnt,lable[cnt%len]);
//        fflush(stdout);
//        arr[cnt]=STYLE;
//        ++cnt;
//        usleep(50000);
//    }
//    printf("\n");
//}
//int main()
//{
//    process_v1();
//    return 0;
//}
void process_v2(double total,double cur)
{
    char arr[NUM] = { 0 };
    const char* lable = "|/-\\";
    int len = strlen(lable), i = 0;
    static int cnt = 0;
    int num = (int)(cur*100)/total;
    for(;i < num; ++i)
    {
        arr[i] = STYLE;
    }
    printf("[%-100s][%-3d%%][%c]\r",arr,num,lable[cnt%len]);
    if(cur >= total)
        printf("\r\n");
    ++cnt;
    fflush(stdout);
}

int main()
{
    double total = 1024,cur = 0;
    srand((unsigned int)(time(0)));
    while(cur<total)
    {
        int rate = rand()%(20);
        process_v2(total,cur);
        if(cur+rate>=total)
            process_v2(total,total);
        cur += rate;
        usleep(50000);
    }
    return 0;
}
