/* command.c - building and freeing the parsed command structures. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "command.h"

void *xrealloc(void *pointer, size_t size)
{
    void *result = realloc(pointer, size);
    if (result == NULL) {
        perror("minishell: out of memory");
        exit(EXIT_FAILURE);
    }
    return result;
}

char *xstrdup(const char *text)
{
    size_t size = strlen(text) + 1;
    return memcpy(xrealloc(NULL, size), text, size);
}

Command *command_new(void)
{
    Command *command = xrealloc(NULL, sizeof *command);
    memset(command, 0, sizeof *command);
    command->argv = xrealloc(NULL, sizeof *command->argv);
    command->argv[0] = NULL;
    return command;
}

void command_free(Command *command)
{
    if (command == NULL)
        return;
    for (int i = 0; i < command->argc; i++)
        free(command->argv[i]);
    free(command->argv);
    free(command->input_file);
    free(command->output_file);
    free(command);
}

void command_add_arg(Command *command, char *argument)
{
    /* Room for the new argument and the terminating NULL. */
    command->argv = xrealloc(command->argv,
                             (command->argc + 2) * sizeof *command->argv);
    command->argv[command->argc++] = argument;
    command->argv[command->argc] = NULL;
}

/* If a redirection is repeated, the last one wins. */
void command_set_input(Command *command, char *file)
{
    free(command->input_file);
    command->input_file = file;
}

void command_set_output(Command *command, char *file, int append)
{
    free(command->output_file);
    command->output_file = file;
    command->append = append;
}

void command_line_init(CommandLine *line)
{
    memset(line, 0, sizeof *line);
}

void command_line_add(CommandLine *line, Command *command)
{
    if (line->command_count < MAX_PIPELINE)
        line->commands[line->command_count++] = command;
    else
        command_free(command);
}

void command_line_assign(CommandLine *line, char *name, char *value)
{
    line->assignments = xrealloc(line->assignments,
        (line->assignment_count + 1) * sizeof *line->assignments);
    line->assignments[line->assignment_count].name = name;
    line->assignments[line->assignment_count].value = value;
    line->assignment_count++;
}

void command_line_free(CommandLine *line)
{
    for (int i = 0; i < line->command_count; i++)
        command_free(line->commands[i]);
    for (int i = 0; i < line->assignment_count; i++) {
        free(line->assignments[i].name);
        free(line->assignments[i].value);
    }
    free(line->assignments);
    command_line_init(line);
}
