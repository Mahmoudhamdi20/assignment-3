%{
/*
 * shell.l - Flex scanner for minishell.
 *
 * Splits one command line into tokens for the Bison parser:
 *   WORD, '|', '<', '>', '>>', '&', '=', NEWLINE
 * Spaces and tabs are skipped, and '#' at the start of a token begins a
 * comment. "$VAR" stays inside the WORD; it is expanded at execution time.
 *
 * '=' is an operator only in an assignment (NAME=value at the start of a
 * line). Anywhere else it is ordinary text, so "ls --color=auto" works.
 */
#include <string.h>
#include "command.h"
#include "lexer.h"
#include "shell.tab.h"

/* True while the next word could be the start of a command. */
static int command_position = 1;

static int word_token(const char *text)
{
    yylval.str = xstrdup(text);
    return WORD;
}
%}

%option noyywrap nounput noinput

/* ST_ASSIGN_OP: the '=' comes next.  ST_VALUE: the assigned value comes next. */
%x ST_ASSIGN_OP ST_VALUE

NAME      [A-Za-z_][A-Za-z0-9_]*
WORDCHAR  [^ \t\r\n|<>&]

%%

[ \t\r]+            { /* ignore whitespace */ }
"#"[^\n]*           { /* ignore comments */ }
\n                  { return NEWLINE; }

"|"                 { command_position = 1; return PIPE; }
"&"                 { command_position = 1; return AMP; }
"<"                 { command_position = 0; return REDIR_IN; }
">>"                { command_position = 0; return REDIR_APPEND; }
">"                 { command_position = 0; return REDIR_OUT; }

{NAME}"="{WORDCHAR}* {
                        if (command_position) {
                            /* Return only NAME now; rescan "=value". */
                            int name_length = (int)(strchr(yytext, '=') - yytext);
                            yyless(name_length);
                            BEGIN(ST_ASSIGN_OP);
                        }
                        return word_token(yytext);
                    }

{WORDCHAR}+         { command_position = 0; return word_token(yytext); }

<ST_ASSIGN_OP>"="   { BEGIN(ST_VALUE); return ASSIGN; }

<ST_VALUE>{WORDCHAR}+       { BEGIN(INITIAL); return word_token(yytext); }
<ST_VALUE>[ \t\r\n|<>&]     { /* empty value: "NAME=" */
                              yyless(0);
                              BEGIN(INITIAL);
                              return word_token("");
                            }
<ST_VALUE><<EOF>>           { BEGIN(INITIAL); return word_token(""); }

%%

static YY_BUFFER_STATE line_buffer;

/* Make the scanner read from the given string. */
void lexer_start(const char *line)
{
    command_position = 1;
    BEGIN(INITIAL);
    line_buffer = yy_scan_string(line);
}

/* Release the buffer of the current line. */
void lexer_finish(void)
{
    yy_delete_buffer(line_buffer);
}

/* Release all scanner memory before the shell exits. */
void lexer_destroy(void)
{
    yylex_destroy();
}
