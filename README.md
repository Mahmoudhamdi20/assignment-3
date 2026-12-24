# MinShell

A small Bash-like shell written in C with Flex and Bison.

CSE233 Operating Systems, Assignment 3. Mahmoud Hamdi (22101361).

## Build and run

Needs Linux (or WSL) with gcc, make, flex and bison 3.0 or newer:

    sudo apt install build-essential flex bison
    make
    ./minishell          # start the shell (exit or Ctrl-D to leave)
    ./minishell -e       # also echo each input line, useful for logs
    make test            # automatic checks, transcript in logs/
    make clean

## Files

| File | Purpose |
|---|---|
| shell.l | Flex scanner: tokens |
| shell.y | Bison grammar: builds a CommandLine structure |
| command.c/.h | The command structures, creation and cleanup |
| expand.c/.h | `$VAR` expansion |
| builtins.c/.h | `cd`, `pwd`, `exit` |
| executor.c/.h | fork/exec, redirection, pipeline, background jobs |
| main.c, shell.h, lexer.h | Shell loop, signals, shared declarations |

Flow: `getline` -> Flex -> Bison -> CommandLine -> executor.

## Features

- External commands with arguments, searched through PATH
- Built-ins `cd [dir]`, `pwd`, `exit [n]`, also with redirection
- `<`, `>`, `>>` and a single pipeline `cmd1 | cmd2`
- `$VAR` expansion and `NAME=value` assignment (exported immediately)
- Empty, blank and comment (`#`) lines are ignored
- Error messages for unknown commands, failed `cd`, bad files and syntax errors
- `cd` with no directory reports this and goes to `$HOME`

## Extra features

Background commands with `&`, `${VAR}` and `$?`, comments, and Ctrl-C handling.

## Known limitations

- No quoting or escaping: `echo "a b"` passes the quote characters through.
- Only one pipe per line; no `;`, `&&`, `||`, globbing (`*`) or `~`.
- No `2>` redirection.
- `NAME=value command` is not supported (assignments need their own line).
- An undefined variable gives an empty argument (Bash would remove the word).
- If a redirection is repeated (`> a > b`), only the last file is opened.
- No job control (`jobs`, `fg`, `bg`); finished background jobs are reported
  before the next prompt.


