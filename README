# xv6 with Signal Support

This repository contains a modified version of the x86 edition of xv6, a small teaching operating system based on Unix Version 6. The main addition is a basic signal-handling interface for user processes.

## Features

- Signal-related system calls for sending signals, setting handlers, managing signal masks, waiting for signals, and returning from handlers
- Default, ignored, and user-defined signal actions
- Support for pending signals, `SIGSTOP`, `SIGCONT`, and `SIGCHLD`
- Console `Ctrl-C` and `Ctrl-Z` input that sends signals to the configured foreground process
- A user program named `signaltests` with tests for signal handling and related behavior

## Build and Run

The build requires GNU Make, an i386 ELF C toolchain, and QEMU. A Linux environment or WSL is recommended. If your cross-compiler uses the `i386-jos-elf-` prefix, pass it to Make.

```sh
make
make qemu
```

To run without a graphical display, use:

```sh
make qemu-nox
```

At the xv6 shell prompt, run the signal tests with:

```sh
signaltests
```

See the `Makefile` for available build and emulator targets.

## Limitations

This is a teaching implementation and is not a complete POSIX signal system.

- Faults do not yet generate `SIGSEGV` or `SIGILL`
- There is no timer for `SIGVTALRM`
- Signal delivery does not interrupt all blocking system calls
- Shell job tracking is incomplete, so `fg` and `bg` should be considered preliminary
