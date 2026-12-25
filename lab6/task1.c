#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/time.h>
#include <time.h>

void print_info(const char *name)
{
    struct timeval tv;
    gettimeofday(&tv, NULL);

    struct tm *t = localtime(&tv.tv_sec);

    printf("%s: PID = %d, PPID = %d, Время = %02d:%02d:%02d:%03ld\n",
           name, getpid(), getppid(),
           t->tm_hour, t->tm_min, t->tm_sec,
           tv.tv_usec / 1000);

    fflush(stdout);
}

int main()
{
    pid_t pid1, pid2;

    pid1 = fork();

    if (pid1 < 0)
    {
        perror("Ошибка fork");
        return 1;
    }

    if (pid1 == 0)
    {
        print_info("Дочерний процесс 1");
        sleep(5);
        return 0;
    }

    pid2 = fork();

    if (pid2 < 0)
    {
        perror("Ошибка fork");
        waitpid(pid1, NULL, 0);
        return 1;
    }

    if (pid2 == 0)
    {
        print_info("Дочерний процесс 2");
        sleep(5);
        return 0;
    }

    print_info("Родительский процесс");

    system("ps -x");

    waitpid(pid1, NULL, 0);
    waitpid(pid2, NULL, 0);

    return 0;
}