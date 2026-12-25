#include <stdio.h>
#include <stdlib.h>
#include <termios.h>
#include <unistd.h>
#include <errno.h>

int wait_key(void) {
    struct termios old, current;

    if (tcgetattr(STDIN_FILENO, &old) == -1)
        return -1;

    current = old;
    current.c_lflag &= ~(ICANON | ECHO);

    if (tcsetattr(STDIN_FILENO, TCSANOW, &current) == -1)
        return -1;

    int c = getc(stdin);

    if (tcsetattr(STDIN_FILENO, TCSANOW, &old) == -1)
        return -1;

    return c == EOF ? -1 : 0;
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        printf("Usage: %s filename N\n", argv[0]);
        return 1;
    }

    char *end;
    errno = 0;
    long n = strtol(argv[2], &end, 10);

    if (errno || end == argv[2] || *end != '\0' || n < 0) {
        printf("Invalid number of lines\n");
        return 1;
    }

    FILE *file = fopen(argv[1], "r");
    if (file == NULL) {
        perror("Opening error");
        return 1;
    }

    int c, error = 0;
    long lines = 0;

    while ((c = fgetc(file)) != EOF) {
        if (n > 0 && lines == n) {
            printf("Press any key to continue...\n");

            if (fflush(stdout) == EOF || wait_key() == -1) {
                fprintf(stderr, "Output or keyboard error\n");
                error = 1;
                break;
            }

            lines = 0;
        }

        if (putc(c, stdout) == EOF) {
            perror("Writing error");
            error = 1;
            break;
        }

        if (c == '\n' && n > 0)
            lines++;
    }

    if (ferror(file)) {
        perror("Reading error");
        error = 1;
    }

    if (fclose(file) == EOF) {
        perror("Closing error");
        error = 1;
    }

    if (fflush(stdout) == EOF) {
        perror("Output error");
        error = 1;
    }

    return error;
}