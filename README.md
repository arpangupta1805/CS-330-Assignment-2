# CS-330 : Assignment 2

## Description

In this assignment, you will implement a shell.

- The name of the shell should be your roll number (`24110051`). When you run the shell program, it creates a child process that waits for the user to enter the command and execute it. It shows the prompt, which is your roll number, followed by the path to the current working directory. For example,

```bash
cs330 # ./24110051
<You can exit the shell using Ctrl+Q>
24110051:~/cs330-home/$
```

- It works correctly for the built-in commands like `cd`, `pwd`, `exit`, `kill`, and `echo` by invoking your implementation of these commands.

- The shell takes one command and runs it with zero or more arguments. There is no support/need for pipes or redirection.

- To exit from your shell, capture any signal or key-combination and enforce the termination of the shell program. None of the child processes created remain live after exiting.

## Build & Run

```bash
make clean && make
./24110051
```

## Files

- `src/main.cpp` — Entry point, REPL execution loop.
- `src/shell.cpp` — Shell prompt formatting, command dispatcher, and environment logic.
- `src/terminal.cpp` — POSIX raw mode configurations, interactive line editing, arrow-key navigation, and tab-cycling completion.
- `src/parser.cpp` — Command-line tokenizer handling quotes, escapes, and word boundaries.
- `src/completion.cpp` — Autocomplete engine resolving executables in `PATH` and files/directories.
- `src/builtins.cpp` — Core implementations for built-in commands (`cd`, `pwd`, `echo`, `kill`, `exit`, `help`, `clear`, `history`).
- `src/executor.cpp` — Process spawning (`fork` + `execvp`), signal handling, and child lifetime management.

## Built-in commands implemented

- `cd [dir]` — Changes current directory. No arguments defaults to `$HOME`.
- `pwd` — Prints absolute current working directory.
- `echo [args...]` — Prints arguments, supporting environment variable expansion and quoting.
- `kill <pid>` — Sends `SIGTERM` to the specified process.
- `exit` — Terminates the shell safely.
- `history` — Shows recent command history.
- `clear` — Clears the screen.
- `help` — Prints help usage instructions.

Anything else is run as an external program via `fork` + `execvp`.

## Exiting the shell

- `exit` command
- Ctrl+Q
- Ctrl+D on an empty line
- SIGTERM / SIGHUP sent to the shell

Ctrl+C only interrupts the currently running command, it does not exit the shell. Every command runs in its own process group, so on exit the shell cleans up active child processes to ensure no orphans are left running.
