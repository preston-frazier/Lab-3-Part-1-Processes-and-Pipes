// pipes_processes2.c — cat scores | grep Lakers  (2 processes)
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

static void die(const char *m){ perror(m); exit(1); }

int main(void) {
    int pfd[2];
    if (pipe(pfd) == -1) die("pipe");

    pid_t cpid = fork();
    if (cpid < 0) die("fork");

    if (cpid == 0) {
        // Child: run grep
        if (dup2(pfd[0], STDIN_FILENO) == -1) die("dup2 grep stdin");
        close(pfd[0]); close(pfd[1]);           // close both ends
        execlp("grep", "grep", "Lakers", (char*)NULL);
        die("execlp grep");
    }

    // Parent: run cat scores
    if (dup2(pfd[1], STDOUT_FILENO) == -1) die("dup2 cat stdout");
    close(pfd[0]); close(pfd[1]);

    execlp("cat", "cat", "scores", (char*)NULL);
    die("execlp cat");
    return 0; // not reached, but silences warnings
}
