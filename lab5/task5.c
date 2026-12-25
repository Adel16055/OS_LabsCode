#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

int main(int argc, char *argv[]) {

    if (argc != 3) {
        printf("Использование: %s источник назначение\n", argv[0]);
        return 1;
    }

    FILE *source = fopen(argv[1], "r");

    if (source == NULL) {
        perror("Ошибка открытия исходного файла");
        return 1;
    }

    struct stat info, dest_info;
    int error = 0;

    if (fstat(fileno(source), &info) == -1) {

        perror("Ошибка получения информации о файле");
        error = 1;

    } else if (stat(argv[2], &dest_info) == 0 &&
               info.st_dev == dest_info.st_dev &&
               info.st_ino == dest_info.st_ino) {

        fprintf(stderr, "Нельзя копировать файл в самого себя\n");
        error = 1;

    } else {

        FILE *destination = fopen(argv[2], "w");

        if (destination == NULL) {

            perror("Ошибка открытия файла назначения");
            error = 1;

        } else {

            int c;

            while ((c = fgetc(source)) != EOF) {

                if (fputc(c, destination) == EOF) {

                    perror("Ошибка записи");
                    error = 1;
                    break;
                }
            }

            if (ferror(source)) {
                perror("Ошибка чтения");
                error = 1;
            }

            if (fclose(destination) == EOF) {
                perror("Ошибка закрытия файла назначения");
                error = 1;
            }

            if (!error && chmod(argv[2], info.st_mode & 0777) == -1) {
                perror("Ошибка изменения прав доступа");
                error = 1;
            }
        }
    }

    if (fclose(source) == EOF) {
        perror("Ошибка закрытия исходного файла");
        error = 1;
    }

    if (!error)
        printf("Файл успешно скопирован\n");

    return error;
}