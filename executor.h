/* executor.h - runs a parsed command line. */
#ifndef EXECUTOR_H
#define EXECUTOR_H

#include "command.h"
#include "shell.h"

/* Expand variables, then run the line. Updates state->last_status. */
void execute_line(CommandLine *line, ShellState *state);

/* Collect finished background processes so they do not stay zombies. */
void reap_background(void);

#endif
