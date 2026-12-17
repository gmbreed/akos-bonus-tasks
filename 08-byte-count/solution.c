#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
    if (argc < 2) {
        return 1;
    }

    int fd[2];
    if (pipe(fd) == -1) {
        perror("pipe");
        return 1;
    }

    pid_t pid = fork();

    if (pid == -1) {
        perror("fork");
        return 1;
    }

    if (pid == 0) {  // сын
        dup2(fd[1], STDOUT_FILENO);
        close(fd[0]);
        close(fd[1]);
        execvp(argv[1], argv + 1);
        _exit(127);
    }

    // родитель
    close(fd[1]);

    uint64_t bytes = 0;
    char buf[4096];
    while (1) {
        ssize_t n = read(fd[0], buf, sizeof(buf));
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
        bytes += n;
    }
    close(fd[0]);

    int status;
    while (waitpid(pid, &status, 0) == -1) {
        if (errno != EINTR) {
            perror("waitpid");
            return 1;
        }
    }

    int code = 0;
    if (WIFEXITED(status)) {  // завершился сам
        code = WEXITSTATUS(status);
    } else if (WIFSIGNALED(status)) {  // сына убил сигнал
        code = WTERMSIG(status) + 128;
    }

    printf("%llu %d\n", (unsigned long long)bytes, code);

    return 0;
}
