#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <stdio.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
    if (argc < 2) {
        return 1;
    }

    int fd = open(argv[1], O_RDONLY);
    if (fd == -1) {
        perror("open");
        return 1;
    }

    struct stat st;

    int code = fstat(fd, &st);
    if (code == -1) {
        perror("fstat");
        close(fd);
        return 1;
    }
    if (st.st_size == 0) {  // пустой файл откинули, mmap на 0 байт нельзя
        close(fd);
        printf("0 0\n");
        return 0;
    }

    char *file = mmap(NULL, st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);
    if (file == MAP_FAILED) {
        perror("mmap");
        return 1;
    }

    long long best_line = 0;
    long long best_len = 0;
    long long line = 1;  // номер текущей строки
    long long len = 0;   // длина текущей строки

    for (off_t i = 0; i < st.st_size; ++i) {
        if (file[i] == '\n') {
            if (best_line == 0 || len > best_len) {
                best_line = line;
                best_len = len;
            }
            ++line;
            len = 0;
        } else {
            ++len;
        }
    }

    // хвост без LF тоже строка
    if (file[st.st_size - 1] != '\n') {
        if (best_line == 0 || len > best_len) {
            best_line = line;
            best_len = len;
        }
    }

    munmap(file, st.st_size);

    printf("%lld %lld\n", best_line, best_len);

    return 0;
}
