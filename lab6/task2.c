#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <limits.h>
#include <errno.h>

int is_file(const char *path)
{
    struct stat st;

    return stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

int compare_files(const char *path1, const char *path2)
{
    FILE *f1 = fopen(path1, "rb");
    FILE *f2 = fopen(path2, "rb");

    if (f1 == NULL || f2 == NULL)
    {
        perror("Ошибка открытия файла");

        if (f1) fclose(f1);
        if (f2) fclose(f2);

        return 1;
    }

    int c1, c2;
    int equal = 1;
    size_t bytes = 0;

    while (1)
    {
        c1 = fgetc(f1);
        c2 = fgetc(f2);

        if (c1 != EOF) bytes++;
        if (c2 != EOF) bytes++;

        if (ferror(f1) || ferror(f2))
        {
            perror("Ошибка чтения");
            fclose(f1);
            fclose(f2);
            return 1;
        }

        if (c1 != c2)
        {
            equal = 0;
            break;
        }

        if (c1 == EOF)
            break;
    }

    fclose(f1);
    fclose(f2);

    printf("PID=%d | %s <-> %s | Байт=%zu | %s\n",
           getpid(), path1, path2, bytes,
           equal ? "ОДИНАКОВЫЕ" : "РАЗНЫЕ");

    return 0;
}

void wait_child(void)
{
    pid_t pid;

    do {
        pid = wait(NULL);
    } while (pid == -1 && errno == EINTR);

    if (pid == -1)
    {
        perror("Ошибка ожидания процесса");
        exit(1);
    }
}

int main(int argc, char *argv[])
{
    if (argc != 4)
    {
        printf("Использование: %s Dir1 Dir2 N\n", argv[0]);
        return 1;
    }

    char *end;
    long N = strtol(argv[3], &end, 10);

    if (*end != '\0' || N <= 0 || N > INT_MAX)
    {
        printf("N должно быть положительным числом\n");
        return 1;
    }

    DIR *dir1 = opendir(argv[1]);
    DIR *dir2 = opendir(argv[2]);

    if (dir1 == NULL || dir2 == NULL)
    {
        perror("Ошибка открытия каталога");

        if (dir1) closedir(dir1);
        if (dir2) closedir(dir2);

        return 1;
    }

    struct dirent *entry1, *entry2;

    char path1[PATH_MAX];
    char path2[PATH_MAX];

    int active = 0;
    int maximum = 0;

    setvbuf(stdout, NULL, _IONBF, 0);

    while ((entry1 = readdir(dir1)) != NULL)
    {
        if (snprintf(path1, sizeof(path1), "%s/%s",
                     argv[1], entry1->d_name) >= sizeof(path1))
            continue;

        if (!is_file(path1))
            continue;

        rewinddir(dir2);

        while ((entry2 = readdir(dir2)) != NULL)
        {
            if (snprintf(path2, sizeof(path2), "%s/%s",
                         argv[2], entry2->d_name) >= sizeof(path2))
                continue;

            if (!is_file(path2))
                continue;

            if (active >= N)
            {
                wait_child();
                active--;
            }

            pid_t pid = fork();

            if (pid == 0)
            {
                _exit(compare_files(path1, path2));
            }
            else if (pid > 0)
            {
                active++;

                if (active > maximum)
                    maximum = active;
            }
            else
            {
                perror("Ошибка fork");
            }
        }
    }

    while (active > 0)
    {
        wait_child();
        active--;
    }

    closedir(dir1);
    closedir(dir2);

    printf("Максимум дочерних процессов без получения статуса: %d\n",
           maximum);

    return 0;
}