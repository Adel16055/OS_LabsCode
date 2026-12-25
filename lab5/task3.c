#include <stdio.h>
#include <termios.h>
#include <unistd.h>

int main(int argc, char *argv[]) {

    if (argc != 2) {
        printf("Использование: %s имя_файла\n", argv[0]);
        return 1;
    }

    FILE *file = fopen(argv[1], "w");

    if (file == NULL) {
        perror("Ошибка открытия файла");
        return 1;
    }

    struct termios old, current;

    int error = 0;
    int c;

    if (tcgetattr(STDIN_FILENO, &old) == -1) {

        perror("Ошибка получения настроек терминала");
        error = 1;

    } else {

        current = old;

        current.c_lflag &= ~ICANON;

        if (tcsetattr(STDIN_FILENO, TCSANOW, &current) == -1) {

            perror("Ошибка настройки терминала");
            error = 1;

        } else {

            printf("Введите текст (Ctrl+F для завершения):\n");

            while ((c = getc(stdin)) != EOF && c != 6) {

                if (fputc(c, file) == EOF) {
                    perror("Ошибка записи");
                    error = 1;
                    break;
                }
            }

            if (ferror(stdin)) {
                perror("Ошибка чтения");
                error = 1;
            }

            if (tcsetattr(STDIN_FILENO, TCSANOW, &old) == -1) {
                perror("Ошибка восстановления настроек терминала");
                error = 1;
            }
        }
    }

    if (fclose(file) == EOF) {
        perror("Ошибка закрытия файла");
        error = 1;
    }

    if (!error)
        printf("\nФайл успешно сохранён\n");

    return error;
}