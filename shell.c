/*
 * File: shell.c
 * Authors: Bahar Kayhan, Beyza Nur Caglar
 * Date: 31 March 2024
 * Description: A small Unix shell that runs commands and logs them.
 */

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define MAX_COMMAND_SIZE 1024
#define LOG_FILE "log.txt"

void run_command(char *command);
void run_child(char *command);
void print_file(const char *file_name);
char *find_in_path(const char *command);
void log_command(const char *command);

int main(void) {
    char command[MAX_COMMAND_SIZE];

    while (1) {
        if (write(STDOUT_FILENO, "$ ", 2) == -1) {
            perror("write");
            exit(EXIT_FAILURE);
        }

        /* Leave room for the terminating '\0' */
        ssize_t bytes_read = read(STDIN_FILENO, command, sizeof(command) - 1);
        if (bytes_read == -1) {
            perror("read");
            exit(EXIT_FAILURE);
        }
        if (bytes_read == 0) { /* Ctrl+D */
            write(STDOUT_FILENO, "\n", 1);
            break;
        }

        command[bytes_read] = '\0';
        command[strcspn(command, "\n")] = '\0';

        if (command[0] != '\0') {
            run_command(command);
        }
    }

    return 0;
}

/* Runs a command in a child process and logs it if it succeeds */
void run_command(char *command) {
    if (strcmp(command, "exit") == 0) {
        exit(EXIT_SUCCESS);
    }

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return;
    }
    if (pid == 0) {
        run_child(command);
    }

    int status;
    if (waitpid(pid, &status, 0) == -1) {
        perror("waitpid");
        return;
    }

    if (WIFEXITED(status) && WEXITSTATUS(status) == EXIT_SUCCESS) {
        log_command(command);
    }
}

/* Runs in the child process and never returns */
void run_child(char *command) {
    /* whereis: written with help from Stack Overflow */
    if (strncmp(command, "whereis ", 8) == 0) {
        char *path = find_in_path(command + 8);
        if (path == NULL) {
            fprintf(stderr, "%s: command not found\n", command + 8);
            exit(EXIT_FAILURE);
        }
        printf("%s\n", path);
        free(path);
        exit(EXIT_SUCCESS);
    }

    if (strncmp(command, "cat ", 4) == 0) {
        print_file(command + 4);
        exit(EXIT_SUCCESS);
    }

    /* Try a program in the current directory first, then search PATH */
    if (strchr(command, '/') == NULL) {
        char local_path[MAX_COMMAND_SIZE + 2];
        snprintf(local_path, sizeof(local_path), "./%s", command);
        execl(local_path, command, (char *)NULL);
    }
    execlp(command, command, (char *)NULL);

    if (errno == ENOENT) {
        fprintf(stderr, "%s: command not found\n", command);
    } else {
        perror(command);
    }
    exit(EXIT_FAILURE);
}

/* Writes the contents of a file to standard output */
void print_file(const char *file_name) {
    int file_fd = open(file_name, O_RDONLY);
    if (file_fd == -1) {
        perror(file_name);
        exit(EXIT_FAILURE);
    }

    char buffer[4096];
    ssize_t bytes_read;
    while ((bytes_read = read(file_fd, buffer, sizeof(buffer))) > 0) {
        if (write(STDOUT_FILENO, buffer, bytes_read) == -1) {
            perror("write");
            exit(EXIT_FAILURE);
        }
    }
    if (bytes_read == -1) {
        perror(file_name);
        exit(EXIT_FAILURE);
    }

    close(file_fd);
}

/* Returns the full path of a command found in PATH, or NULL. Free the result. */
char *find_in_path(const char *command) {
    const char *path = getenv("PATH");
    if (path == NULL) {
        return NULL;
    }

    char *path_copy = strdup(path); /* strtok changes the string it is given */
    if (path_copy == NULL) {
        perror("strdup");
        return NULL;
    }

    char *result = NULL;
    for (char *dir = strtok(path_copy, ":"); dir != NULL; dir = strtok(NULL, ":")) {
        char full_path[PATH_MAX];
        snprintf(full_path, sizeof(full_path), "%s/%s", dir, command);
        if (access(full_path, X_OK) == 0) {
            result = strdup(full_path);
            break;
        }
    }

    free(path_copy);
    return result;
}

/* Appends a command to the log file with the current time */
void log_command(const char *command) {
    int log_fd = open(LOG_FILE, O_WRONLY | O_APPEND | O_CREAT, 0644);
    if (log_fd == -1) {
        perror(LOG_FILE);
        return;
    }

    /* Time handling: written with help from ChatGPT */
    struct timeval now;
    gettimeofday(&now, NULL);
    time_t seconds = now.tv_sec;
    char timestamp[32];
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", localtime(&seconds));

    if (dprintf(log_fd, "%s.%03d\t%s\n", timestamp, (int)(now.tv_usec / 1000), command) < 0) {
        perror(LOG_FILE);
    }
    close(log_fd);
}
