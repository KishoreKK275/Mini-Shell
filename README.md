# Minishell

A lightweight Unix shell implemented in C, supporting built-in commands, external command execution, pipelines, background/foreground job control, and signal handling.

---

## Features

- **Built-in command support** — handles common shell built-ins like `cd`, `pwd`, `echo`, `exit`, `jobs`, `fg`, `bg`, and more
- **External command execution** — runs external binaries loaded from `external_commands.txt`
- **Pipeline support** — chains multiple commands with `|`
- **Job control** — background (`&`) and foreground execution, stop/resume with `Ctrl+Z` / `fg` / `bg`
- **Signal handling** — custom handlers for `SIGINT`, `SIGTSTP`, and `SIGCHLD`
- **Dynamic prompt** — change the shell prompt at runtime using `PS1=<newprompt>`
- **ANSI color output** — color-coded prompt, errors, and job status messages

---

## File Structure

```
.
├── main.c                  # Entry point; initializes prompt and starts input loop
├── scan_input.c            # Main input loop, signal setup, fork/exec logic
├── commands.c              # Built-in execution, job list management, pipeline execution, external command loading
├── main.h                  # Header — structs, macros, and function declarations
└── external_commands.txt   # Newline or space-separated list of recognized external commands
```

---

## Build

```bash
gcc main.c scan_input.c commands.c -o minishell
```

---

## Usage

```bash
./minishell
```

The shell starts with the default prompt `Minishell$:`.

### Change the prompt

```
Minishell$: PS1=myshell>
myshell> 
```

Note: Spaces are not allowed in the prompt string.

---

## Supported Built-in Commands

| Command      | Description                                      |
|--------------|--------------------------------------------------|
| `cd <dir>`   | Change working directory (`cd` alone goes to `$HOME`) |
| `pwd`        | Print current working directory                  |
| `echo $$`    | Print shell PID                                  |
| `echo $?`    | Print exit status of last command                |
| `echo $SHELL`| Print value of `$SHELL` environment variable     |
| `jobs`       | List current background/stopped jobs             |
| `fg`         | Bring most recently stopped job to foreground    |
| `bg`         | Resume most recently stopped job in background   |
| `exit`       | Exit the shell                                   |

---

## Job Control

Run a command in the background by appending `&`:

```
Minishell$: sleep 10 &
[1234] running in bg
```

List running/stopped jobs:

```
Minishell$: jobs
[1] 1234 Running     sleep 10
```

Suspend a foreground process with `Ctrl+Z`, then resume it:

```
Minishell$: fg       # bring to foreground
Minishell$: bg       # resume in background
```

---

## Pipeline Execution

Commands can be chained using `|`:

```
Minishell$: ls | grep main
```

Up to 10 commands in a single pipeline are supported.

---

## External Commands

External commands are loaded at startup from `external_commands.txt`. The file contains command names separated by spaces or newlines. Any binary listed there can be executed by name.

Example entries:
```
ls grep cat ps
```

If a command is not found in either the built-in list or the external commands file, the shell prints:

```
<command>: Command not found
```

---

## Signal Behavior

| Signal    | Foreground process running | No foreground process     |
|-----------|----------------------------|---------------------------|
| `SIGINT`  | Forwarded to child         | Reprints prompt           |
| `SIGTSTP` | Forwarded to child         | Reprints prompt           |
| `SIGCHLD` | Background job reaped automatically and removed from job list | — |

---

## Limitations

- Maximum input length: 100 characters
- Maximum pipeline depth: 10 commands
- Maximum arguments per command: 10
- External commands list limited to 160 entries
- Built-in `echo` only handles `$$`, `$?`, and `$SHELL` — no general variable expansion
- No I/O redirection (`<`, `>`, `>>`)
- No command history or tab completion

---

## License

This project is for educational purposes.
