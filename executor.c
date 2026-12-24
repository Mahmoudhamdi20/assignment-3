/*
 * executor.c - process creation, redirection and pipelines.
 *
 * Descriptor rule: every descriptor opened for a redirection or a pipe is
 * closed as soon as it has been copied onto stdin/stdout with dup2().
 */
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include "builtins.h"
#include "executor.h"
#include "expand.h"

/* Replace *word with its expanded form. */
static void expand_in_place(char **word, int last_status)
{
    if (*word == NULL)
        return;
    char *expanded = expand_word(*word, last_status);
    free(*word);
    *word = expanded;
}

static void expand_command(Command *command, int last_status)
{
    for (int i = 0; i < command->argc; i++)
        expand_in_place(&command->argv[i], last_status);
    expand_in_place(&command->input_file, last_status);
    expand_in_place(&command->output_file, last_status);
}

/* Open path and make it become descriptor target. Returns 0 or -1. */
static int redirect(const char *path, int flags, int target)
{
    int fd = open(path, flags, 0666);   /* final mode depends on umask */
    if (fd < 0) {
        fprintf(stderr, "minishell: %s: %s\n", path, strerror(errno));
        return -1;
    }
    if (fd != target) {
        if (dup2(fd, target) < 0) {
            perror("minishell: dup2");
            close(fd);
            return -1;
        }
        close(fd);
    }
    return 0;
}

static int apply_redirections(const Command *command)
{
    if (command->input_file != NULL &&
        redirect(command->input_file, O_RDONLY, STDIN_FILENO) != 0)
        return -1;

    if (command->output_file != NULL) {
        int flags = O_WRONLY | O_CREAT | (command->append ? O_APPEND : O_TRUNC);
        if (redirect(command->output_file, flags, STDOUT_FILENO) != 0)
            return -1;
    }
    return 0;
}

/* Runs in a child process and never returns. */
static void run_child(const Command *command, ShellState *state, int background)
{
    /* Foreground children react to Ctrl-C normally; background ones do not. */
    signal(SIGINT, background ? SIG_IGN : SIG_DFL);
    signal(SIGQUIT, background ? SIG_IGN : SIG_DFL);

    if (apply_redirections(command) != 0)
        _exit(1);
    if (command->argc == 0)             /* e.g. "> file" */
        _exit(0);

    if (is_builtin(command->argv[0])) { /* built-in inside a pipeline or '&' */
        int status = run_builtin(command, state);
        fflush(stdout);
        _exit(status);
    }

    execvp(command->argv[0], command->argv);    /* searches PATH */

    /* Only reached if execvp failed. 127 = not found, 126 = cannot run. */
    int error = errno;
    if (error == ENOENT && strchr(command->argv[0], '/') == NULL)
        fprintf(stderr, "minishell: %s: command not found\n", command->argv[0]);
    else
        fprintf(stderr, "minishell: %s: %s\n", command->argv[0], strerror(error));
    _exit(error == ENOENT ? 127 : 126);
}

/* Wait for one child and convert its wait status to an exit status. */
static int wait_for(pid_t pid)
{
    int status;
    while (waitpid(pid, &status, 0) < 0) {
        if (errno != EINTR) {
            perror("minishell: waitpid");
            return 1;
        }
    }
    if (WIFEXITED(status))
        return WEXITSTATUS(status);
    if (WIFSIGNALED(status)) {
        int number = WTERMSIG(status);
        if (number == SIGINT)
            putchar('\n');
        else if (number != SIGPIPE)
            fprintf(stderr, "minishell: %s\n", strsignal(number));
        return 128 + number;
    }
    return 1;
}

/* A background job must not read the commands typed to the shell. */
static void detach_stdin(const Command *command)
{
    if (command->input_file == NULL &&
        redirect("/dev/null", O_RDONLY, STDIN_FILENO) != 0)
        _exit(1);
}

static void run_single(const Command *command, ShellState *state, int background)
{
    fflush(stdout);                     /* do not duplicate buffered output */
    pid_t pid = fork();
    if (pid < 0) {
        perror("minishell: fork");
        state->last_status = 1;
        return;
    }
    if (pid == 0) {
        if (background)
            detach_stdin(command);
        run_child(command, state, background);
    }
    if (background) {
        printf("[background] pid %ld\n", (long)pid);
        state->last_status = 0;
    } else {
        state->last_status = wait_for(pid);
    }
}

static void run_pipeline(const Command *left, const Command *right,
                         ShellState *state, int background)
{
    int ends[2];                        /* ends[0] read, ends[1] write */
    if (pipe(ends) != 0) {
        perror("minishell: pipe");
        state->last_status = 1;
        return;
    }
    fflush(stdout);

    pid_t first = fork();
    if (first == 0) {
        if (background)
            detach_stdin(left);
        if (dup2(ends[1], STDOUT_FILENO) < 0)
            _exit(1);
        close(ends[0]);
        close(ends[1]);
        run_child(left, state, background);
    }

    pid_t second = first > 0 ? fork() : -1;
    if (second == 0) {
        if (dup2(ends[0], STDIN_FILENO) < 0)
            _exit(1);
        close(ends[0]);
        close(ends[1]);
        run_child(right, state, background);
    }

    /* The parent must close both ends, or the reader never sees EOF. */
    close(ends[0]);
    close(ends[1]);

    if (first < 0 || second < 0) {
        perror("minishell: fork");
        if (first > 0)
            wait_for(first);
        state->last_status = 1;
        return;
    }
    if (background) {
        printf("[background] pids %ld %ld\n", (long)first, (long)second);
        state->last_status = 0;
    } else {
        wait_for(first);
        state->last_status = wait_for(second);  /* status of the last command */
    }
}

/*
 * A foreground built-in runs in the shell itself, so stdin and stdout are
 * saved first and restored after the command.
 */
static void run_builtin_in_shell(const Command *command, ShellState *state)
{
    fflush(stdout);
    /* Copies are numbered 10 or higher and are not inherited across exec. */
    int saved_in = fcntl(STDIN_FILENO, F_DUPFD_CLOEXEC, 10);
    int saved_out = fcntl(STDOUT_FILENO, F_DUPFD_CLOEXEC, 10);

    if (apply_redirections(command) == 0)
        state->last_status = run_builtin(command, state);
    else
        state->last_status = 1;
    fflush(stdout);

    if (saved_in >= 0) {
        dup2(saved_in, STDIN_FILENO);
        close(saved_in);
    }
    if (saved_out >= 0) {
        dup2(saved_out, STDOUT_FILENO);
        close(saved_out);
    }
}

void execute_line(CommandLine *line, ShellState *state)
{
    /* Assignments are applied left to right, so "A=1 B=$A" works. */
    for (int i = 0; i < line->assignment_count; i++) {
        Assignment *a = &line->assignments[i];
        expand_in_place(&a->value, state->last_status);
        if (setenv(a->name, a->value, 1) != 0) {
            perror("minishell: setenv");
            state->last_status = 1;
            return;
        }
    }
    if (line->assignment_count > 0) {
        state->last_status = 0;
        return;
    }
    if (line->command_count == 0)       /* empty or comment line */
        return;

    for (int i = 0; i < line->command_count; i++)
        expand_command(line->commands[i], state->last_status);

    const Command *first = line->commands[0];
    if (line->command_count == 2)
        run_pipeline(first, line->commands[1], state, line->background);
    else if (!line->background && first->argc > 0 && is_builtin(first->argv[0]))
        run_builtin_in_shell(first, state);
    else
        run_single(first, state, line->background);
}

void reap_background(void)
{
    int status;
    pid_t pid;
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0)
        printf("[done] pid %ld\n", (long)pid);
}
