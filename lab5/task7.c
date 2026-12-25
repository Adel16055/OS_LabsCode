#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <limits.h>
#include <errno.h>

typedef struct {
    char path[PATH_MAX];
    char name[NAME_MAX + 1];
    off_t size;
} FileInfo;

FileInfo *files = NULL;
size_t count = 0;

int collect_files(const char *directory) {

    DIR *dir = opendir(directory);

    if (dir == NULL) {
        perror("Ошибка открытия каталога");
        return 1;
    }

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

        if (strcmp(entry->d_name, ".") == 0 ||
            strcmp(entry->d_name, "..") == 0)
            continue;

        char path[PATH_MAX];

        int length = snprintf(path, sizeof(path),
                              "%s/%s", directory,
                              entry->d_name);

        if (length < 0 || length >= sizeof(path)) {
            fprintf(stderr, "Слишком длинный путь\n");
            error = 1;
            continue;
        }

        struct stat info;

        if (lstat(path, &info) == -1) {
            perror("Ошибка получения информации о файле");
            error = 1;
            continue;
        }

        if (S_ISDIR(info.st_mode)) {

            if (collect_files(path) != 0)
                error = 1;

        } else if (S_ISREG(info.st_mode)) {

            FileInfo *temp = realloc(
                files, (count + 1) * sizeof(FileInfo)
            );

            if (temp == NULL) {
                perror("Ошибка выделения памяти");
                error = 1;
                break;
            }

            files = temp;

            strcpy(files[count].path, path);
            strcpy(files[count].name, entry->d_name);

            files[count].size = info.st_size;
            count++;
        }
    }

    if (closedir(dir) == -1) {
        perror("Ошибка закрытия каталога");
        error = 1;
    }

    return error;
}

int compare_size(const void *a, const void *b) {

    const FileInfo *f1 = a;
    const FileInfo *f2 = b;

    if (f1->size < f2->size)
        return -1;

    if (f1->size > f2->size)
        return 1;

    return strcmp(f1->name, f2->name);
}

int compare_name(const void *a, const void *b) {

    const FileInfo *f1 = a;
    const FileInfo *f2 = b;

    return strcmp(f1->name, f2->name);
}

int copy_file(const char *source, const char *destination) {

    FILE *in = fopen(source, "rb");

    if (in == NULL) {
        perror("Ошибка открытия исходного файла");
        return 1;
    }

    FILE *out = fopen(destination, "wbx");

    if (out == NULL) {

        perror("Ошибка открытия файла назначения");

        if (fclose(in) == EOF)
            perror("Ошибка закрытия файла");

        return 1;
    }

    int c;
    int error = 0;

    while ((c = fgetc(in)) != EOF) {

        if (fputc(c, out) == EOF) {
            perror("Ошибка записи");
            error = 1;
            break;
        }
    }

    if (ferror(in)) {
        perror("Ошибка чтения");
        error = 1;
    }

    if (fclose(in) == EOF) {
        perror("Ошибка закрытия файла");
        error = 1;
    }

    if (fclose(out) == EOF) {
        perror("Ошибка закрытия файла");
        error = 1;
    }

    if (error)
        unlink(destination);

    return error;
}

int main(int argc, char *argv[]) {

    if (argc != 4) {

        printf("Использование: %s источник 1|2 назначение\n",
               argv[0]);

        return 1;
    }

    if (strcmp(argv[2], "1") != 0 &&
        strcmp(argv[2], "2") != 0) {

        printf("Неверный критерий сортировки\n");
        return 1;
    }

    char source[PATH_MAX];

    if (realpath(argv[1], source) == NULL) {
        perror("Ошибка пути исходного каталога");
        return 1;
    }

    if (collect_files(source) != 0) {

        free(files);
        return 1;
    }

    if (count > 1) {

        if (strcmp(argv[2], "1") == 0)
            qsort(files, count, sizeof(FileInfo), compare_size);

        else
            qsort(files, count, sizeof(FileInfo), compare_name);
    }

    if (mkdir(argv[3], 0755) == -1) {

        perror("Ошибка создания каталога");
        free(files);
        return 1;
    }

    char destination[PATH_MAX];

    if (realpath(argv[3], destination) == NULL) {

        perror("Ошибка пути каталога назначения");
        free(files);
        return 1;
    }

    int error = 0;

    for (size_t i = 0; i < count; i++) {

        char path[PATH_MAX];

        int length = snprintf(
            path, sizeof(path), "%s/%s",
            destination, files[i].name
        );

        if (length < 0 || length >= sizeof(path)) {

            fprintf(stderr, "Слишком длинный путь\n");
            error = 1;
            continue;
        }

        if (copy_file(files[i].path, path) == 0) {

            printf("Каталог: %s\n", destination);
            printf("Файл: %s\n", files[i].name);
            printf("Размер: %lld байт\n\n",
                   (long long)files[i].size);

        } else {

            error = 1;
        }
    }

    printf("Найдено файлов: %zu\n", count);

    free(files);

    return error;
}