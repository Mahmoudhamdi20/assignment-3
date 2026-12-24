/*
 * shell.y - Bison grammar for minishell.
 *
 * Builds a CommandLine structure from one input line. Nothing is executed
 * here; main() hands the finished structure to the executor.
 */
%{
#include <stdio.h>
#include <stdlib.h>
%}

%code requires {
#include "command.h"
}

%code {
int yylex(void);
static void yyerror(CommandLine *result, const char *message);
}

%parse-param { CommandLine *result }
%define parse.error verbose

%union {
    char    *str;      /* text of a WORD              */
    Command *cmd;      /* one command being built     */
    int      flag;     /* was the line ended by '&' ? */
}

%token <str> WORD   "word"
%token PIPE         "|"
%token REDIR_IN     "<"
%token REDIR_OUT    ">"
%token REDIR_APPEND ">>"
%token AMP          "&"
%token ASSIGN       "="
%token NEWLINE      "end of line"

%type <cmd>  command
%type <flag> background

/* Free values that Bison throws away after a syntax error. */
%destructor { free($$); }         <str>
%destructor { command_free($$); } <cmd>

%%

input
    : end                               /* empty or comment-only line */
    | pipeline background end           { result->background = $2; }
    | assignments end
    ;

end
    : %empty
    | NEWLINE
    ;

background
    : %empty                            { $$ = 0; }
    | AMP                               { $$ = 1; }
    ;

pipeline
    : command                           { command_line_add(result, $1); }
    | command PIPE command              { command_line_add(result, $1);
                                          command_line_add(result, $3); }
    ;

command
    : WORD                              { $$ = command_new(); command_add_arg($$, $1); }
    | REDIR_IN WORD                     { $$ = command_new(); command_set_input($$, $2); }
    | REDIR_OUT WORD                    { $$ = command_new(); command_set_output($$, $2, 0); }
    | REDIR_APPEND WORD                 { $$ = command_new(); command_set_output($$, $2, 1); }
    | command WORD                      { $$ = $1; command_add_arg($$, $2); }
    | command REDIR_IN WORD             { $$ = $1; command_set_input($$, $3); }
    | command REDIR_OUT WORD            { $$ = $1; command_set_output($$, $3, 0); }
    | command REDIR_APPEND WORD         { $$ = $1; command_set_output($$, $3, 1); }
    ;

assignments
    : assignment
    | assignments assignment
    ;

assignment
    : WORD ASSIGN WORD                  { command_line_assign(result, $1, $3); }
    ;

%%

static void yyerror(CommandLine *result, const char *message)
{
    (void)result;
    fprintf(stderr, "minishell: %s\n", message);
}
