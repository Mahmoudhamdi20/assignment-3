/*
 * main.c - the shell loop: prompt, read a line, parse it, execute it.
 *
 * Usage: ./minishell        normal use
 *        ./minishell -e     also print each line read (for output logs)
 */
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>
#include "command.h"
#include "executor.h"
#include "lexer.h"
#include "shell.h"
#include "shell.tab.h"

#define PROMPT "minishell> "

static volatile sig_atomic_t interrupted = 0;

static void on_sigint(int number)
{
    (void)number;
    interrupted = 1;
}

/* Ctrl-C and Ctrl-\ must not kill an interactive shell. */
static void setup_signals(void)
{
    struct sigaction action;
    memset(&action, 0, sizeof action);
    action.sa_handler = on_sigint;      /* no SA_RESTART: stops getline() */
    sigemptyset(&action.sa_mask);
    sigaction(SIGINT, &action, NULL);
    signal(SIGQUIT, SIG_IGN);
}

/* Send one line through Flex and Bison, then execute the result. */
static void process_line(const char *text, ShellState *state)
{
    CommandLine line;
    command_line_init(&line);

    lexer_start(text);
    int parse_result = yyparse(&line);
    lexer_finish();

    if (parse_result == 0)
        execute_line(&line, state);
    else
        state->last_status = 2;         /* syntax error: run nothing */
    command_line_free(&line);
}

int main(int argc, char **argv)
{
    ShellState state = { 0, 0, 0 };
    int echo = argc > 1 && strcmp(argv[1], "-e") == 0;
    char *text = NULL;
    size_t capacity = 0;

    state.interactive = isatty(STDIN_FILENO);
    if (state.interactive)
        setup_signals();

    /* Unbuffered, so commands that read stdin see the remaining input. */
    setvbuf(stdin, NULL, _IONBF, 0);

    while (!state.should_exit) {
        reap_background();
        fputs(PROMPT, stdout);
        fflush(stdout);

        interrupted = 0;
        errno = 0;
        ssize_t length = getline(&text, &capacity, stdin);
        if (interrupted) {              /* Ctrl-C: start a fresh line */
            clearerr(stdin);
            putchar('\n');
            continue;
        }
        if (length < 0) {               /* Ctrl-D / end of input */
            puts(state.interactive ? "exit" : "");
            break;
        }
        if (echo) {
            fputs(text, stdout);
            if (text[length - 1] != '\n')
                putchar('\n');
            fflush(stdout);
        }
        process_line(text, &state);
    }

    free(text);
    lexer_destroy();
    return state.last_status;
}
