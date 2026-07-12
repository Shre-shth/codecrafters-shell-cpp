```markdown
# Custom POSIX Shell

A lightweight, custom command-line interpreter built from scratch to dive deep into operating system concepts, process creation, and low-level system calls. This project implements a fully functional interactive REPL (Read-Eval-Print Loop) that handles command parsing, built-in operations, environment path resolution, and I/O redirection.

---

## 🚀 Features

*   **Interactive REPL:** A continuous loop that prints a prompt, reads user input, parses commands, and executes them.
*   **Built-in Commands:** Native support for standard shell builtins:
    *   `exit`: Safely terminates the shell session (supports exit codes).
    *   `echo`: Prints text arguments to the terminal, respecting whitespaces and quotes.
    *   `type`: Identifies whether a command is a shell builtin or an external executable located in the system `PATH`.
    *   **Directory Navigation:** Full support for `pwd` (Print Working Directory) and `cd` (Change Directory, including relative paths, absolute paths, and `~` home directory expansion).
*   **External Command Execution:** Searches, locates, and runs external binaries across the system by dynamically parsing the `PATH` environment variable.
*   **Advanced Argument Parsing:** 
    *   Handles single quotes (`'...'`) and double quotes (`"..."`) to preserve spaces.
    *   Supports backslash (`\`) escaping for special characters inside and outside quotes.
*   **Stream Redirection:** Directs output streams seamlessly to files:
    *   `>` or `1>`: Redirect standard output (`stdout`), overwriting the file.
    *   `>>` or `1>>`: Append standard output to a file.
    *   `2>`: Redirect standard error (`stderr`), overwriting the file.
    *   `2>>`: Append standard error to a file.

---

## 🛠️ Getting Started

### Prerequisites

Ensure you have a modern C++ compiler (`g++` or `clang++`) and `make` installed on your Linux/Unix machine. 

On Ubuntu/Debian:
```bash
sudo apt update
sudo apt install build-essential

```

### Installation & Compilation

1. Clone this repository to your local machine:
```bash
git clone [https://github.com/yourusername/custom-shell.git](https://github.com/yourusername/custom-shell.git)
cd custom-shell

```


2. Compile the source code:
```bash
g++ -std=c++17 src/main.cpp -o your_shell

```


3. Run the shell:
```bash
./your_shell

```



---

## 💻 Usage Examples

### Running Builtins & External Programs

```bash
$ my-shell> echo "Hello World"
Hello World

$ my-shell> type echo
echo is a shell builtin

$ my-shell> type grep
grep is /usr/bin/grep

$my-shell> cd /tmp$ my-shell> pwd
/tmp

```

### Handling Complex Arguments and Quotes

```bash
$ my-shell> echo "cat    and    dog"
cat    and    dog

$ my-shell> echo 'single '\'' quotes'
single ' quotes

```

### File Redirection

```bash
# Redirecting standard output
$ my-shell> echo "Log entry" > output.txt

# Appending standard error to a log file
$ my-shell> ls non_existent_file 2>> error.log

```

---

## 🏗️ Architecture Under the Hood

The shell follows a structured, three-stage lifecycle for every command entered:

1. **Tokenizer / Parser:** The input string is broken down into semantic tokens. It manually tracks quote states (single vs. double) and backslash escape rules to ensure arguments with spaces or special characters are treated as a single literal block where appropriate.
2. **Path Resolution:** If the command isn't flagged as a native builtin, the shell splits the system's `PATH` environment variable by its delimiter (`:`) and checks each directory sequentially to see if the executable exists and has execution permissions.
3. **Process Execution:** Using the `fork()` system call, the shell creates a child process. Inside the child, if file descriptors for redirection (`>`, `2>`, etc.) are present, the shell calls `dup2()` to swap out `stdout`/`stderr` before invoking `execvp()` to run the binary. The parent process safely utilizes `waitpid()` to prevent zombie processes and ensure standard synchronous behavior.

```

```
