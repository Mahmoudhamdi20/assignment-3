/* lexer.h - functions provided by shell.l to the main loop. */
#ifndef LEXER_H
#define LEXER_H

void lexer_start(const char *line);
void lexer_finish(void);
void lexer_destroy(void);

#endif
