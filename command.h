/*
 * command.h - internal representation of a parsed command line.
 *
 * The parser fills these structures and the executor reads them.
 * All strings stored here are owned by the structure and freed with it.
 */
#ifndef COMMAND_H
#define COMMAND_H

#include <stddef.h>

#define MAX_PIPELINE 2          /* the grammar allows cmd1 | cmd2 */

/* One simple command with its optional redirections. */
typedef struct {
    char **argv;                /* NULL-terminated argument vector */
    int    argc;
    char  *input_file;          /* "< file", or NULL               */
    char  *output_file;         /* "> file" / ">> file", or NULL   */
    int    append;              /* 1 for ">>"                      */
} Command;

/* One NAME=value assignment. */
typedef struct {
    char *name;
    char *value;
} Assignment;

/* Everything found on one input line. */
typedef struct {
    Command    *commands[MAX_PIPELINE];
    int         command_count;
    Assignment *assignments;
    int         assignment_count;
    int         background;     /* 1 if the line ended with '&'    */
} CommandLine;

/* Allocation helpers that stop the program if memory runs out. */
void *xrealloc(void *pointer, size_t size);
char *xstrdup(const char *text);

Command *command_new(void);
void command_free(Command *command);
/* These take ownership of the string passed in. */
void command_add_arg(Command *command, char *argument);
void command_set_input(Command *command, char *file);
void command_set_output(Command *command, char *file, int append);

void command_line_init(CommandLine *line);
void command_line_add(CommandLine *line, Command *command);
void command_line_assign(CommandLine *line, char *name, char *value);
void command_line_free(CommandLine *line);

#endif
