#include <stdio.h>
#include <dirent.h>
#include <errno.h>

int show_directory(const char *path) {

    DIR *dir = opendir(path);

    if (dir == NULL) {
        perror("Ошибка открытия каталога");
        return 1;
    }

    printf("\nКаталог: %s\n", path);

    struct dirent *entry;
    int error = 0;

    while (1) {

        errno = 0;
        entry = readdir(dir);

        if (entry == NULL) {

            if (errno != 0) {
                perror("Ошибка чтения каталога");
                error = 1;
            }

            break;
        }

        printf("%s\n", entry->d_name);
    }

    if (closedir(dir) == -1) {
        perror("Ошибка закрытия каталога");
        error = 1;
    }

    return error;
}

int main(int argc, char *argv[]) {

    if (argc != 2) {
        printf("Использование: %s каталог\n", argv[0]);
        return 1;
    }

    int error1 = show_directory(".");
    int error2 = show_directory(argv[1]);

    return error1 || error2;
}