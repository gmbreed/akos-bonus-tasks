#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <sys/signalfd.h>
#include <unistd.h>

int main() {
    sigset_t mask;  // блокировка
    sigemptyset(&mask);
    sigaddset(&mask, SIGUSR1);
    sigaddset(&mask, SIGTERM);

    if (sigprocmask(SIG_BLOCK, &mask, NULL) == -1) {
        perror("sigprocmask");
        return 1;
    }

    int sfd = signalfd(-1, &mask, 0);  // сигналы теперь приходят как данные из sfd
    if (sfd == -1) {
        perror("signalfd");
        return 1;
    }

    printf("%d\n", getpid());
    fflush(stdout);

    int count = 0;
    struct signalfd_siginfo info;

    while (1) {
        ssize_t n = read(sfd, &info, sizeof(info));  // спим, пока не придет сигнал
        if (n == -1) {
            if (errno == EINTR) {
                continue;
            } else {
                perror("read");
                return 1;
            }
        }
        if (n != sizeof(info)) {
            return 1;
        }

        if (info.ssi_signo == SIGTERM) {
            close(sfd);
            return 0;
        }
        if (info.ssi_signo == SIGUSR1) {
            ++count;
            printf("%d\n", count);
            fflush(stdout);
        }
    }
}
