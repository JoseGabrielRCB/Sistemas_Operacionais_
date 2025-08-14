#include <stdlib.h>
#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>
int main()
{
    int pid;
    pid = fork();
    int num = 0;
    printf("%d", num);
    if (pid == 0)
    {
        // print child
        num = 1;
    }
    else if(pid >0)
    {
        // print parent
        num = 2;
    }
    printf("%d", num);

    return 0;
}