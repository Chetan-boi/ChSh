# ChSh (Chetan Shell)

`ChSh` is a Unix-like command-line shell I wrote from scratch in C++. 

## Features

- Runs your executables using `fork` and `execvp`
- Chain any number of commands, e.g. `ls ~ | grep M > Folders_with_m.txt && wc -l Folders_with_m.txt || echo No Folders with M`.
- `>` overwrites a file, `>>` appends to a file, `<` reads from the file.
- `&&` only runs if previous command worked. `||` only runs if previous command failed. `;` always runs.
- Variables: `export NAME=Chetan`, then `echo "Hi $NAME"`. `"` also keep words together.
- The prompt shows your folder (with `~` for home) and turns red if the last command failed.

Built-in commands:

| Command | What it does |
|---|---|
| `cd` | changes current directory |
| `pwd` | shows the folder you're in |
| `history` | shows your commands history, saved in `~/.ChSh_history` |
| `export` | sets a variable |
| `exit` | closes the shell |


## Architecture

```mermaid
graph TD
    A["main.cpp: the loop"] --> B["lexer.cpp: read a line, split it into words, fill in ~ and $NAME"]
    B --> C["parser.cpp: work out each command, its files and what joins them"]
    C --> D{"executor.cpp: what kind of command?"}
    D -->|"built-in"| E["run it inside the shell"]
    D -->|"program"| F["fork + execvp"]
    D -->|"has a |"| G["one fork per command, joined with pipe + dup2"]
    E --> H["next command on the line, or back to main.cpp"]
    F --> H
    G --> H
```

## Quick Start (macOS)

Download and run the latest release (macOS 13.3+, Intel or Apple Silicon):

```bash
curl -L https://github.com/Chetan-boi/ChSh/releases/latest/download/chsh-macos.tar.gz | tar xz && ./ChSh
```

## Examples

![ChSh running pipes, redirection, variables and cd](Screenshots/ChSh.png)

