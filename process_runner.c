#include <stdio.h>
#include <unistd.h>

int main(void)
{
    printf("Child process started. PID = %d\n", getpid());
    fflush(stdout);

    while (1)
    {
        pause();
    }

    return 0;
}
