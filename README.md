# Mini Shell

A small Unix shell written in C with system calls such as `fork`, `exec`, `waitpid`, `open`, `read` and `write`.

> Developed by Bahar Kayhan and Beyza Nur Çağlar.

```console
$ pwd
/home/user/demo
$ cat hello.txt
Hello from Mini Shell
$ whereis ls
/bin/ls
$ unknown
unknown: command not found
$ exit
```

## Features

- Runs programs from the current directory or from `PATH`, each in its own child process
- Built-in `cat <file>`, `whereis <command>` and `exit`
- Saves every successful command to `log.txt` with the date and time
- Exits cleanly with `exit` or `Ctrl+D`

Example `log.txt`:

```
2026-12-27 22:18:26.281	pwd
2026-12-27 22:18:28.433	whereis ls
```

## Build and run

You need a C compiler and `make` on Linux or macOS.

```bash
git clone https://github.com/beyzanurcaglar/Mini-Shell.git
cd Mini-Shell
make
./shell
```

## How it works

1. The shell prints `$` and reads a line with `read`.
2. `fork` creates a child process.
3. The child handles `cat` and `whereis` itself and runs anything else with `exec`.
4. The parent waits with `waitpid` and logs the command if it succeeded.

## Limitations

- Commands other than `cat` and `whereis` do not accept arguments, so `ls` works but `ls -l` does not.
- Pipes, redirection, background jobs and `cd` are not supported.
