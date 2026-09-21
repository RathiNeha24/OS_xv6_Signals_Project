
#ifndef _SIGNAL_H_
#define _SIGNAL_H_

// signal numbers, using standard linux values so it feels familiar
#define SIGINT    2
#define SIGILL    4
#define SIGKILL   9
#define SIGUSR1   10
#define SIGSEGV   11
#define SIGTERM   15
#define SIGCHLD   17
#define SIGCONT   18
#define SIGSTOP   19
#define SIGVTALRM 26

#define NSIG 32

typedef void (*sighandler_t)(int);

// default handler values, dono ko function pointer jaisa treat karenge
#define SIG_DFL ((sighandler_t)0)
#define SIG_IGN ((sighandler_t)1)

// struct for sigaction syscall, teammate mostly uses this
struct sigaction {
  sighandler_t sa_handler;
  uint sa_mask;
  int sa_flags;
};

// for sigprocmask syscall
#define SIG_BLOCK   0
#define SIG_UNBLOCK 1
#define SIG_SETMASK 2

#endif
