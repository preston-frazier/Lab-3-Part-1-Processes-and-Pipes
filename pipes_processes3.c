// pipes_processes3.c — Usage: ./pipes_processes3 <pattern>
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

static void die(const char *m){ perror(m); exit(1); }

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <pattern>\n", argv[0]);
        return 1;
    }

    int p_cat_grep[2], p_grep_sort[2];
    if (pipe(p_cat_grep)  == -1) die("pipe cat->grep");
    if (pipe(p_grep_sort) == -1) die("pipe grep->sort");

    pid_t pid_grep = fork();
    if (pid_grep < 0) die("fork grep");

    if (pid_grep == 0) {
        // P2: grep argv[1]
        if (dup2(p_cat_grep[0], STDIN_FILENO) == -1) die("dup2 grep in");
        if (dup2(p_grep_sort[1], STDOUT_FILENO) == -1) die("dup2 grep out");
        close(p_cat_grep[0]); close(p_cat_grep[1]);
        close(p_grep_sort[0]); close(p_grep_sort[1]);
        execlp("grep", "grep", argv[1], (char*)NULL);
        die("execlp grep");
    }

    pid_t pid_sort = fork();
    if (pid_sort < 0) die("fork sort");

    if (pid_sort == 0) {
        // P3: sort
        if (dup2(p_grep_sort[0], STDIN_FILENO) == -1) die("dup2 sort in");
        close(p_cat_grep[0]); close(p_cat_grep[1]);
        close(p_grep_sort[0]); close(p_grep_sort[1]);
        execlp("sort", "sort", (char*)NULL);
        die("execlp sort");
    }

    // P1: cat scores
    if (dup2(p_cat_grep[1], STDOUT_FILENO) == -1) die("dup2 cat out");
    close(p_cat_grep[0]); close(p_cat_grep[1]);
    close(p_grep_sort[0]); close(p_grep_sort[1]);

    execlp("cat", "cat", "scores", (char*)NULL);
    die("execlp cat");
    return 0; // not reached, silences warnings
}
