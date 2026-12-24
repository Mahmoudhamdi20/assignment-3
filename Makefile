# Makefile for minishell. Requires gcc, make, flex and bison.
CC      = gcc
CFLAGS  = -Wall -Wextra -g -std=gnu11
OBJS    = main.o command.o expand.o builtins.o executor.o shell.tab.o lex.yy.o

all: minishell

minishell: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

# Parser: creates shell.tab.c and shell.tab.h
shell.tab.c: shell.y command.h
	bison -d -o shell.tab.c shell.y
shell.tab.h: shell.tab.c ;

# Scanner: needs the token numbers from the parser header
lex.yy.c: shell.l shell.tab.h lexer.h command.h
	flex -o lex.yy.c shell.l

main.o: main.c command.h executor.h lexer.h shell.h shell.tab.h
command.o: command.c command.h
expand.o: expand.c expand.h command.h
builtins.o: builtins.c builtins.h command.h shell.h
executor.o: executor.c executor.h builtins.h expand.h command.h shell.h
shell.tab.o: shell.tab.c command.h
lex.yy.o: lex.yy.c shell.tab.h lexer.h command.h

test: minishell
	bash run_tests.sh

clean:
	rm -f minishell $(OBJS) shell.tab.c shell.tab.h lex.yy.c

.PHONY: all test clean
