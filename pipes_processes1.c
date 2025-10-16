// pipes_processes1.c — two-way parent<->child via two pipes
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <string.h>
#include <sys/wait.h>

#define BUF 256

static void strip_newline(char *s) {
    size_t n = strlen(s);
    if (n && s[n-1] == '\n') s[n-1] = '\0';
}

int main(void) {
    int fd1[2]; // P1 -> P2
    int fd2[2]; // P2 -> P1

    const char fixed_str[] = "howard.edu";
    const char tail_str[]  = "gobison.org";

    if (pipe(fd1) == -1) { perror("pipe fd1"); return 1; }
    if (pipe(fd2) == -1) { perror("pipe fd2"); return 1; }

    // P1 prompt and read first input
    char input_str[BUF] = {0};
    printf("Input : ");
    fflush(stdout);
    if (!fgets(input_str, sizeof(input_str), stdin)) {
        fprintf(stderr, "No input\n");
        return 1;
    }
    strip_newline(input_str);

    pid_t p = fork();
    if (p < 0) { perror("fork"); return 1; }

    if (p > 0) {
        // ---------- Parent (P1) ----------
        close(fd1[0]); // not reading from fd1
        close(fd2[1]); // not writing to fd2

        // send first input to child
        ssize_t w = write(fd1[1], input_str, strlen(input_str) + 1);
        if (w < 0) { perror("parent write"); return 1; }
        close(fd1[1]); // EOF to child

        // read back "<first>howard.edu<second>"
        char back[BUF * 2] = {0};
        ssize_t n = read(fd2[0], back, sizeof(back) - 1);
        if (n < 0) { perror("parent read"); return 1; }
        back[sizeof(back) - 1] = '\0';

        // append "gobison.org" and print final output
        char final_out[BUF * 3] = {0};
        snprintf(final_out, sizeof(final_out), "%s%s", back, tail_str);
        printf("Output : %s\n", final_out);
        fflush(stdout);

        close(fd2[0]);
        wait(NULL);
        return 0;
    } else {
        // ---------- Child (P2) ----------
        close(fd1[1]); // not writing to fd1
        close(fd2[0]); // not reading from fd2

        // receive first input
        char concat_str[BUF * 2] = {0};
        ssize_t n = read(fd1[0], concat_str, sizeof(concat_str) - 1);
        if (n < 0) { perror("child read"); exit(1); }
        concat_str[sizeof(concat_str) - 1] = '\0';

        // concat "howard.edu"
        strncat(concat_str, fixed_str, sizeof(concat_str) - strlen(concat_str) - 1);

        // print the intermediate lines
        printf("Other string is: %s\n", fixed_str);
        printf("Output : %s\n", concat_str);
        fflush(stdout);

        // prompt for second input
        char second[BUF] = {0};
        printf("Input : ");
        fflush(stdout);
        if (fgets(second, sizeof(second), stdin)) strip_newline(second);

        // append second and send back to parent
        char to_parent[BUF * 3] = {0};
        snprintf(to_parent, sizeof(to_parent), "%s%s", concat_str, second);

        ssize_t w = write(fd2[1], to_parent, strlen(to_parent) + 1);
        if (w < 0) { perror("child write"); exit(1); }

        close(fd1[0]);
        close(fd2[1]);
        exit(0);
    }
}
