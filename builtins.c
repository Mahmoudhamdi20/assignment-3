/*
 * builtins.c - cd, pwd and exit.
 *
 * cd and exit must run in the shell process itself: a child process cannot
 * change its parent's working directory or make its parent terminate.
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "builtins.h"

static int builtin_cd(const Command *command)
{
    const char *target = command->argv[1];

    if (command->argc > 2) {
        fprintf(stderr, "minishell: cd: too many arguments\n");
        return 1;
    }
    if (target == NULL) {
        target = getenv("HOME");
        if (target == NULL || *target == '\0') {
            fprintf(stderr, "minishell: cd: no directory given and HOME is not set\n");
            return 1;
        }
        fprintf(stderr, "minishell: cd: no directory given, going to HOME (%s)\n",
                target);
    }

    char *old_directory = getcwd(NULL, 0);
    if (chdir(target) != 0) {
        fprintf(stderr, "minishell: cd: %s: %s\n", target, strerror(errno));
        free(old_directory);
        return 1;
    }

    /* Keep $PWD and $OLDPWD correct. */
    char *new_directory = getcwd(NULL, 0);
    if (old_directory != NULL)
        setenv("OLDPWD", old_directory, 1);
    if (new_directory != NULL)
        setenv("PWD", new_directory, 1);
    free(old_directory);
    free(new_directory);
    return 0;
}

static int builtin_pwd(void)
{
    char *directory = getcwd(NULL, 0);
    if (directory == NULL) {
        perror("minishell: pwd");
        return 1;
    }
    puts(directory);
    free(directory);
    return 0;
}

/* "exit" or "exit N". The main loop does the cleanup and returns. */
static int builtin_exit(const Command *command, ShellState *state)
{
    int status = state->last_status;

    if (command->argc > 2) {
        fprintf(stderr, "minishell: exit: too many arguments\n");
        return 1;
    }
    if (command->argc == 2) {
        char *end;
        long value = strtol(command->argv[1], &end, 10);
        if (end == command->argv[1] || *end != '\0') {
            fprintf(stderr, "minishell: exit: %s: numeric argument required\n",
                    command->argv[1]);
            return 2;
        }
        status = (int)(value & 0xFF);
    }
    state->should_exit = 1;
    return status;
}

int is_builtin(const char *name)
{
    return strcmp(name, "cd") == 0 || strcmp(name, "pwd") == 0 ||
           strcmp(name, "exit") == 0;
}

int run_builtin(const Command *command, ShellState *state)
{
    if (strcmp(command->argv[0], "cd") == 0)
        return builtin_cd(command);
    if (strcmp(command->argv[0], "pwd") == 0)
        return builtin_pwd();
    return builtin_exit(command, state);
}
