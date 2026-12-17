#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <stdio.h>
#include <unistd.h>

int main() {
    char buf[4096];
    int prev_space = 0;  // был ли пробел последним байтом (в том числе в прошлом блоке)

    while (1) {
        ssize_t n = read(STDIN_FILENO, buf, sizeof(buf));
        if (n == -1) {
            if (errno == EINTR) {
                continue;
            } else {
                perror("read");
                return 1;
            }
        }

        if (n == 0) {
            break;
        }

        // сжимаем прямо в том же буфере, len - сколько оставили
        ssize_t len = 0;
        for (ssize_t i = 0; i < n; ++i) {
            if (buf[i] == ' ') {
                if (prev_space == 1) {
                    continue;
                }
                prev_space = 1;
            } else {
                prev_space = 0;
            }
            buf[len] = buf[i];
            ++len;
        }

        ssize_t len_of_written = 0;
        while (len_of_written < len) {
            ssize_t gg = write(STDOUT_FILENO, buf + len_of_written, len - len_of_written);
            if (gg == -1) {
                if (errno == EINTR) {
                    continue;
                } else {
                    perror("write");
                    return 1;
                }
            }
            len_of_written += gg;
        }
    }

    return 0;
}
