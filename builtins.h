/* builtins.h - commands executed inside the shell process. */
#ifndef BUILTINS_H
#define BUILTINS_H

#include "command.h"
#include "shell.h"

int is_builtin(const char *name);
/* Run a built-in and return its exit status. */
int run_builtin(const Command *command, ShellState *state);

#endif
