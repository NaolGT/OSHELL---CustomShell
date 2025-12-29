# OSHELL Project

## Project Description

OSHELL is a custom shell implementation written in C. It provides a command-line interface for interacting with the operating system, supporting both interactive usage and batch processing of commands from a file. The shell is designed to mimic standard shell behaviors while including specific features for process management, environment control, and command parsing.

## Implemented Features

### Base Features

- **Built-in Commands**: Support for essential shell commands:
  - `cd`: Change directory.
  - `exit`: Terminate the shell.
  - `path`: Manage the search path for executables.
  - `env`, `setenv`, `unsetenv`: Manage environment variables.
- **External Command Execution**: Executes system programs found in the specified path.
- **Batch Mode**: Can accept a file argument to run a script of commands (e.g., `./oshell commands.txt`).
- **Interactive Mode**: robust interactive prompt with valid error handling.

### Additional Features

- **Output Redirection (`>`)**: Redirect standard output of a command to a file.
- **Parallel Execution (`&`)**: Execute multiple commands simultaneously in the background.
- **Conditional Execution**: Support for logical control operators:
  - `&&`: Run the next command only if the previous one succeeded.
  - `||`: Run the next command only if the previous one failed.
- **Sequential Execution (`;`)**: Run multiple commands in sequence.
- **Aliases**: Define shortcuts for commands using the `alias` built-in.
- **Comments**: Support for `#` to basically ignore the rest of the line (comments).

## Compilation Instructions

The project uses a `Makefile` for easy compilation.

To build the project, run:

```bash
make
```

This will generate the `oshell` executable and run it

To clean up build artifacts:

    You just have to type 'exit' or you can with

    ```bash
    make clean

## Execution Instructions

### Interactive Mode

Run the shell without arguments to enter interactive mode:

```bash
./oshell
```

You will see the prompt `$` where you can type commands.

### Batch Mode

To run a script file containing a list of commands:

```bash
./oshell <filename>
```

Example:

```bash
./oshell commands.txt
```
