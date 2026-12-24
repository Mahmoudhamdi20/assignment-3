/* shell.h - state shared by the main loop, executor and built-ins. */
#ifndef SHELL_H
#define SHELL_H

typedef struct {
    int last_status;    /* exit status of the last command ($?) */
    int should_exit;    /* set by the "exit" built-in           */
    int interactive;    /* 1 if standard input is a terminal    */
} ShellState;

#endif
