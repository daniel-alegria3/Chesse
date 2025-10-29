#include "stockfish.h"

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

struct stockfish_process_type {
    pid_t pid;
    int   stdin_fd;  // Write to Stockfish
    int   stdout_fd; // Read from Stockfish
};

static StockfishProcess g_process = NULL;

void cleanup_handler(int sig) {
    if (g_process) {
        close(g_process->stdin_fd);
        close(g_process->stdout_fd);
        kill(g_process->pid, SIGTERM);
        waitpid(g_process->pid, NULL, 0);
        free(g_process);
    }
    exit(0);
}

int set_nonblocking(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags == -1)
        return -1;
    return fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

//------------------------------------------------------------------------------
StockfishProcess stockfish_init(const char *path) {
    int pipe_to_child[2];   // Parent writes, child reads
    int pipe_from_child[2]; // Parent reads, child writes

    if (pipe(pipe_to_child) == -1) {
        perror("pipe_to_child");
        return NULL;
    }

    if (pipe(pipe_from_child) == -1) {
        perror("pipe_from_child");
        close(pipe_to_child[0]);
        close(pipe_to_child[1]);
        return NULL;
    }

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        close(pipe_to_child[0]);
        close(pipe_to_child[1]);
        close(pipe_from_child[0]);
        close(pipe_from_child[1]);
        return NULL;
    }

    if (pid == 0) {
        /// CHILD PROCESS
        dup2(pipe_to_child[0], STDIN_FILENO);
        dup2(pipe_from_child[1], STDOUT_FILENO);

        // Close all pipe file descriptors
        close(pipe_to_child[0]);
        close(pipe_to_child[1]);
        close(pipe_from_child[0]);
        close(pipe_from_child[1]);

        // Execute Stockfish
        execl(path, path, NULL);
        perror("execl");
        exit(1);
    }

    /// PARENT PROCESS
    close(pipe_to_child[0]);   // Close read end of to_child pipe
    close(pipe_from_child[1]); // Close write end of from_child pipe

    // Set from_child pipe to non-blocking
    if (set_nonblocking(pipe_from_child[0]) == -1) {
        perror("set_nonblocking");
        close(pipe_to_child[1]);
        close(pipe_from_child[0]);
        kill(pid, SIGTERM);
        waitpid(pid, NULL, 0);
        return NULL;
    }

    StockfishProcess proc = malloc(sizeof(struct stockfish_process_type));
    if (!proc) {
        perror("malloc");
        // close non-closed pipes
        close(pipe_to_child[1]);
        close(pipe_from_child[0]);
        kill(pid, SIGTERM);
        waitpid(pid, NULL, 0);
        return NULL;
    }

    proc->pid = pid;
    proc->stdin_fd = pipe_to_child[1];
    proc->stdout_fd = pipe_from_child[0];

    return proc;
}

ssize_t stockfish_send(StockfishProcess proc, const char *command) {
    size_t len = strlen(command);
    char  *cmd_with_newline = malloc(len + 2);
    if (!cmd_with_newline) {
        perror("malloc");
        return -1;
    }

    snprintf(cmd_with_newline, len + 2, "%s\n", command);

    ssize_t written = write(proc->stdin_fd, cmd_with_newline, len + 1);
    free(cmd_with_newline);

    if (written < 0) {
        perror("write");
        return -1;
    }

    if (written == (ssize_t)(len + 1))
        return written;
    else
        return -1;
}

ssize_t stockfish_read(StockfishProcess proc, char *buffer, size_t size) {
    if (size == 0)
        return 0;

    ssize_t total = 0;
    while (total < (ssize_t)size - 1) {
        ssize_t n = read(proc->stdout_fd, buffer + total, size - 1 - total);

        if (n > 0) {
            total += n;
        } else if (n == 0) {
            // EOF
            break;
        } else {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                // No more data available right now
                break;
            } else {
                perror("read");
                return -1;
            }
        }
    }

    buffer[total] = '\0';
    return total;
}

ssize_t stockfish_read_until(StockfishProcess proc, const char *marker,
                             char *buffer, size_t size, int timeout_ms) {
    size_t marker_len = strlen(marker);
    size_t total = 0;
    int    elapsed = 0;

    buffer[0] = '\0';

    while (elapsed < timeout_ms) {
        ssize_t n = read(proc->stdout_fd, buffer + total, size - total - 1);

        if (n > 0) {
            total += n;
            buffer[total] = '\0';

            // Check if marker is in buffer
            if (strstr(buffer, marker) != NULL) {
                return 1;
            }

            if (total >= size - 1) {
                fprintf(stderr, "Buffer full before marker found\n");
                return -1;
            }
        } else if (n == 0) {
            // EOF
            return -1;
        } else {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                // No data available, wait a bit
                usleep(10000); // 10ms
                elapsed += 10;
            } else {
                perror("read");
                return -1;
            }
        }
    }

    fprintf(stderr, "Timeout waiting for marker: %s\n", marker);
    return -1;
}

void stockfish_cleanup(StockfishProcess proc) {
    if (!proc)
        return;

    // Send quit command
    stockfish_send(proc, "quit");

    // Give it time to exit gracefully
    usleep(100000); // 100ms

    close(proc->stdin_fd);
    close(proc->stdout_fd);

    // Wait for child process
    int   status;
    pid_t result = waitpid(proc->pid, &status, WNOHANG);

    if (result == 0) {
        // Still running, kill it
        kill(proc->pid, SIGTERM);
        waitpid(proc->pid, &status, 0);
    }

    free(proc);
}
