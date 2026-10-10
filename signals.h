#ifndef SIGNALS_H
#define SIGNALS_H
#define SIGTERM    0
#define SIGKILL    1
#define SIGSTOP    2
#define SIGCONT    3
#define SIGUSR1    4
#define SIGSEGV    5
#define SIGCHLD    6
#define SIGILL     7
#define SIGINT     8
#define SIGVTALRM  9

#define NSIG 10
#define SIG_DFL 0
#define SIG_IGN 1
#define SIG_BLOCK 0
#define SIG_UNBLOCK 1

struct sigaction {
  void (*handler)(int);
};

#endif
