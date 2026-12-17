#define _POSIX_C_SOURCE 200809L
#include <arpa/inet.h>
#include <errno.h>
#include <netdb.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

enum { BLOCK_SIZE = 4096 };

// пишем ровно len байт, 0 - ок, -1 - ошибка
int write_all(int fd, const char *buf, size_t len) {
    size_t len_of_written = 0;
    while (len_of_written < len) {
        ssize_t gg = write(fd, buf + len_of_written, len - len_of_written);
        if (gg == -1) {
            if (errno == EINTR) {
                continue;
            } else {
                return -1;
            }
        }
        len_of_written += gg;
    }
    return 0;
}

// читаем ровно len байт, EOF раньше времени тоже ошибка
int read_all(int fd, char *buf, size_t len) {
    size_t len_of_read = 0;
    while (len_of_read < len) {
        ssize_t gg = read(fd, buf + len_of_read, len - len_of_read);
        if (gg == -1) {
            if (errno == EINTR) {
                continue;
            } else {
                return -1;
            }
        }
        if (gg == 0) {
            return -1;
        }
        len_of_read += gg;
    }
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s HOST PORT\n", argv[0]);
        return 1;
    }

    signal(SIGPIPE, SIG_IGN);  // чтобы при закрытом сервере write вернул ошибку, а не убил нас

    struct addrinfo hints;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    struct addrinfo *res;
    int code = getaddrinfo(argv[1], argv[2], &hints, &res);
    if (code != 0) {
        fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(code));
        return 1;
    }

    // пробуем адреса по очереди, пока какой-то не подключится
    int sock = -1;
    for (struct addrinfo *p = res; p != NULL; p = p->ai_next) {
        sock = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (sock == -1) {
            continue;
        }
        if (connect(sock, p->ai_addr, p->ai_addrlen) == 0) {
            break;
        }
        close(sock);
        sock = -1;
    }
    freeaddrinfo(res);

    if (sock == -1) {
        perror("connect");
        return 1;
    }

    char buf[BLOCK_SIZE];
    char answer[BLOCK_SIZE];

    while (1) {
        ssize_t n = read(STDIN_FILENO, buf, sizeof(buf));
        if (n == -1) {
            if (errno == EINTR) {
                continue;
            } else {
                perror("read");
                close(sock);
                return 1;
            }
        }

        // длина в big-endian, на n == 0 это как раз финальный пакет
        uint32_t len = htonl((uint32_t)n);
        if (write_all(sock, (char *)&len, 4) == -1 || write_all(sock, buf, n) == -1) {
            perror("send");
            close(sock);
            return 1;
        }

        uint32_t answer_len;
        if (read_all(sock, (char *)&answer_len, 4) == -1) {
            fprintf(stderr, "bad answer\n");
            close(sock);
            return 1;
        }
        answer_len = ntohl(answer_len);
        if (answer_len != (uint32_t)n) {
            fprintf(stderr, "bad answer\n");
            close(sock);
            return 1;
        }

        if (n == 0) {  // stdin кончился, сервер ответил нулем
            break;
        }

        if (read_all(sock, answer, n) == -1 || memcmp(answer, buf, n) != 0) {
            fprintf(stderr, "bad answer\n");
            close(sock);
            return 1;
        }

        if (write_all(STDOUT_FILENO, answer, n) == -1) {
            perror("write");
            close(sock);
            return 1;
        }
    }

    close(sock);
    return 0;
}
