// SPDX-License-Identifier: GPL-2.0
/* Small startup watchdog for targets whose BusyBox omits timeout. */
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static volatile sig_atomic_t interrupted;
static void interrupt_command(int sig) { interrupted = sig; }

static long long monotonic_ms(void)
{
    struct timespec now;
    if (clock_gettime(CLOCK_MONOTONIC, &now)) return -1;
    return (long long)now.tv_sec * 1000 + now.tv_nsec / 1000000;
}

static void sleep_ms(long ms)
{
    struct timespec remaining = {ms / 1000, (ms % 1000) * 1000000};
    while (nanosleep(&remaining, &remaining) && errno == EINTR) {}
}

static void stop_group(pid_t child, int first_signal)
{
    /* Keep the direct child unreaped until after KILL, so its PID cannot be
     * recycled while we are still addressing the command's process group. */
    if (child > 1 && child != getpgrp()) {
        kill(-child, first_signal);
        sleep_ms(1000);
        kill(-child, SIGKILL);
    }
    while (waitpid(child, NULL, 0) < 0 && errno == EINTR) {}
}

int main(int argc, char **argv)
{
    char *end;
    long seconds;
    long long start;
    struct sigaction action = {0};
    if (argc < 3) goto usage;
    errno = 0;
    seconds = strtol(argv[1], &end, 10);
    if (errno || end == argv[1] || *end || seconds < 1 || seconds > 3600)
        goto usage;
    for (const char *p = argv[1]; *p; ++p)
        if (*p < '0' || *p > '9') goto usage;
    start = monotonic_ms();
    if (start < 0) { perror("clock_gettime"); return 125; }
    action.sa_handler = interrupt_command;
    sigemptyset(&action.sa_mask);
    if (sigaction(SIGTERM, &action, NULL) || sigaction(SIGINT, &action, NULL) ||
        sigaction(SIGHUP, &action, NULL)) {
        perror("sigaction"); return 125;
    }
    pid_t child = fork();
    if (child < 0) { perror("fork"); return 125; }
    if (!child) {
        if (setpgid(0, 0)) _exit(125);
        action.sa_handler = SIG_DFL;
        sigaction(SIGTERM, &action, NULL);
        sigaction(SIGINT, &action, NULL);
        sigaction(SIGHUP, &action, NULL);
        execvp(argv[2], argv + 2);
        int code = errno == ENOENT ? 127 : 126;
        perror("execvp");
        _exit(code);
    }
    /* Both sides set the group to cover either scheduling order. */
    if (setpgid(child, child) && errno != EACCES && errno != ESRCH) {
        perror("setpgid");
        kill(child, SIGKILL);
        while (waitpid(child, NULL, 0) < 0 && errno == EINTR) {}
        return 125;
    }
    for (;;) {
        int status;
        long long now;
        if (interrupted) {
            int sig = interrupted;
            stop_group(child, sig);
            return 128 + sig;
        }
        pid_t result = waitpid(child, &status, WNOHANG);
        if (result == child) {
            if (WIFEXITED(status)) return WEXITSTATUS(status);
            if (WIFSIGNALED(status)) return 128 + WTERMSIG(status);
            return 125;
        }
        if (result < 0 && errno != EINTR) { perror("waitpid"); return 125; }
        now = monotonic_ms();
        if (now < 0 || now - start >= seconds * 1000LL) {
            stop_group(child, SIGTERM);
            return now < 0 ? 125 : 124;
        }
        sleep_ms(50);
    }
usage:
    fprintf(stderr, "Usage: t113-timeout SECONDS(1..3600) COMMAND [args...]\n");
    return 2;
}
