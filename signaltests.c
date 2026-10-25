#include "types.h"
#include "user.h"
#include "signals.h"

int stdout = 1;
int got;

volatile int sigcount;

void
usr1handler(int signum)
{
  sigcount++;
}

void
sigprocmaskfail(char *msg)
{
  printf(1, "sigprocmask test failed: %s\n", msg);
  exit();
}

void
sigprocmasktest(void)
{
  struct sigaction sa, old, tmp;
  int i, before, pid;
  int fds[2];
  char c;

  printf(1, "sigprocmask test\n");

  sa.handler = usr1handler;
  if(sigaction(SIGUSR1, &sa, &old) < 0)
    sigprocmaskfail("sigaction failed");
  sigcount = 0;

  if(sigprocmask(SIG_BLOCK, 1 << SIGUSR1) != 0)
    sigprocmaskfail("block failed");
  kill(getpid(), SIGUSR1);
  if(sigcount != 0)
    sigprocmaskfail("handler ran while blocked");
  if(sigprocmask(SIG_UNBLOCK, 1 << SIGUSR1) != 0)
    sigprocmaskfail("unblock failed");
  if(sigcount != 1)
    sigprocmaskfail("handler did not run exactly once after unblock");
  sigprocmask(SIG_UNBLOCK, 1 << SIGUSR1);
  if(sigcount != 1)
    sigprocmaskfail("handler ran again on second unblock");

  for(i = 0; i < 3; i++){
    before = sigcount;
    sigprocmask(SIG_BLOCK, 1 << SIGUSR1);
    kill(getpid(), SIGUSR1);
    if(sigcount != before)
      sigprocmaskfail("handler ran while blocked in loop");
    sigprocmask(SIG_UNBLOCK, 1 << SIGUSR1);
    if(sigcount != before + 1)
      sigprocmaskfail("handler did not run once in loop");
  }

  before = sigcount;
  sigprocmask(SIG_BLOCK, 1 << SIGUSR1);
  kill(getpid(), SIGUSR1);
  kill(getpid(), SIGUSR1);
  sigprocmask(SIG_UNBLOCK, 1 << SIGUSR1);
  if(sigcount != before + 1)
    sigprocmaskfail("two signals while blocked should become one");

  if(sigprocmask(5, 1 << SIGUSR1) != -1)
    sigprocmaskfail("bad how was accepted");
  if(sigprocmask(SIG_BLOCK, -1) != -1)
    sigprocmaskfail("negative mask was accepted");
  if(sigprocmask(SIG_BLOCK, 1 << NSIG) != -1)
    sigprocmaskfail("mask with unsupported bit was accepted");

  before = sigcount;
  if(sigprocmask(SIG_BLOCK, (1 << SIGUSR1) | (1 << NSIG)) != -1)
    sigprocmaskfail("mixed bad mask was accepted");
  kill(getpid(), SIGUSR1);
  if(sigcount != before + 1)
    sigprocmaskfail("rejected call changed the mask");

  if(sigprocmask(SIG_BLOCK, (1 << SIGKILL) | (1 << SIGSTOP)) != 0)
    sigprocmaskfail("blocking kill and stop should return 0");
  sigprocmask(SIG_UNBLOCK, (1 << SIGKILL) | (1 << SIGSTOP));

  if(pipe(fds) < 0)
    sigprocmaskfail("pipe failed");
  pid = fork();
  if(pid < 0)
    sigprocmaskfail("fork failed");
  if(pid == 0){
    close(fds[0]);
    if(sigprocmask(SIG_BLOCK, (1 << SIGKILL) | (1 << SIGSTOP)) == 0)
      c = 'y';
    else
      c = 'n';
    write(fds[1], &c, 1);
    while(1)
      ;
  }
  close(fds[1]);
  if(read(fds[0], &c, 1) != 1)
    c = 'n';
  kill(pid, SIGKILL);
  if(wait() != pid)
    sigprocmaskfail("wait did not return the killed child");
  close(fds[0]);
  if(c != 'y')
    sigprocmaskfail("child could not block kill and stop");

  sigprocmask(SIG_BLOCK, 1 << SIGUSR1);
  if(pipe(fds) < 0)
    sigprocmaskfail("pipe failed");
  pid = fork();
  if(pid < 0)
    sigprocmaskfail("fork failed");
  if(pid == 0){
    close(fds[0]);
    c = 'y';
    sigaction(SIGUSR1, &sa, &tmp);
    sigcount = 0;
    kill(getpid(), SIGUSR1);
    if(sigcount != 0)
      c = 'n';
    sigprocmask(SIG_UNBLOCK, 1 << SIGUSR1);
    if(sigcount != 1)
      c = 'n';
    write(fds[1], &c, 1);
    exit();
  }
  close(fds[1]);
  if(read(fds[0], &c, 1) != 1)
    c = 'n';
  wait();
  close(fds[0]);
  sigprocmask(SIG_UNBLOCK, 1 << SIGUSR1);
  if(c != 'y')
    sigprocmaskfail("child did not inherit the mask");

  sigaction(SIGUSR1, &old, &tmp);

  printf(1, "sigprocmask test ok\n");
}

void
sigtest(int sig)
{
  got = sig;
}

void
report(char *name, int ok)
{
  if(ok)
    printf(stdout, "%s passed\n", name);
  else
    printf(stdout, "%s failed\n", name);
}

int
setsig(int sig, void (*h)(int))
{
  struct sigaction sa;
  struct sigaction oldsa;

  sa.handler = h;
  return sigaction(sig, &sa, &oldsa);
}

void
sigactiontest(void)
{
  int ok = 1;

  if(setsig(SIGUSR1, sigtest) < 0)
    ok = 0;
  if(setsig(99, sigtest) >= 0)
    ok = 0;
  if(setsig(SIGKILL, sigtest) >= 0)
    ok = 0;
  if(setsig(SIGSTOP, sigtest) >= 0)
    ok = 0;
  report("sigaction", ok);
}

void
killtest(void)
{
  int ok = 1;

  if(kill(getpid(), 99) >= 0)
    ok = 0;
  if(kill(9999, SIGUSR1) >= 0)
    ok = 0;
  report("kill", ok);
}

void
sigreturntest(void)
{
  report("sigreturn", sigreturn() < 0);
}

void
handlertest(void)
{
  setsig(SIGUSR1, sigtest);
  got = -1;
  kill(getpid(), SIGUSR1);
  sleep(2);
  report("handler", got == SIGUSR1);
}

void
forkhandlertest(void)
{
  int fds[2];
  int pid, n;
  char buf[8];

  if(pipe(fds) < 0){
    report("forkhandler", 0);
    return;
  }
  setsig(SIGUSR1, sigtest);
  pid = fork();
  if(pid < 0){
    report("forkhandler", 0);
    return;
  }
  if(pid == 0){
    close(fds[0]);
    got = -1;
    kill(getpid(), SIGUSR1);
    sleep(2);
    if(got == SIGUSR1)
      write(fds[1], "ok", 2);
    exit();
  }
  close(fds[1]);
  n = read(fds[0], buf, sizeof(buf));
  close(fds[0]);
  wait();
  report("forkhandler", n == 2);
}

void
terminatetest(void)
{
  int pid;

  pid = fork();
  if(pid < 0){
    report("terminate", 0);
    return;
  }
  if(pid == 0){
    setsig(SIGUSR1, (void (*)(int))SIG_DFL);
    while(1)
      sleep(1);
  }
  sleep(5);
  kill(pid, SIGUSR1);
  report("terminate", wait() == pid);
}
int
alivetest(int sig, int ignore)
{
  int fds[2];
  char buf[8];
  int n;

  if(pipe(fds) < 0)
    return 0;
  if(fork() == 0){
    close(fds[0]);
    if(ignore)
      setsig(sig, (void (*)(int))SIG_IGN);
    kill(getpid(), sig);
    sleep(2);
    write(fds[1], "alive", 5);
    exit();
  }
  close(fds[1]);
  n = read(fds[0], buf, sizeof(buf));
  close(fds[0]);
  wait();
  return n == 5;
}

void
ignoretest(void)
{
  report("default ignore", alivetest(SIGCHLD, 0));
  report("SIG_IGN", alivetest(SIGUSR1, 1));
}

int
countbytes(int docont)
{
  int fds[2];
  int pid, n;
  int total = 0;
  char buf[64];

  if(pipe(fds) < 0)
    return -1;
  pid = fork();
  if(pid < 0)
    return -1;
  if(pid == 0){
    close(fds[0]);
    while(1){
      sleep(2);
      write(fds[1], "x", 1);
    }
  }
  close(fds[1]);
  sleep(10);
  kill(pid, SIGSTOP);
  sleep(30);
  if(docont){
    kill(pid, SIGCONT);
    sleep(30);
  }
  kill(pid, SIGKILL);
  wait();

  while((n = read(fds[0], buf, sizeof(buf))) > 0)
    total += n;
  close(fds[0]);
  return total;
}

void
stoptest(void)
{
  int n;

  n = countbytes(0);
  report("stop", n >= 0 && n <= 10);
}

void
conttest(void)
{
  report("continue", countbytes(1) >= 15);
}

void
sigchldtest(void)
{
  int pid;

  setsig(SIGCHLD, sigtest);
  got = -1;
  pid = fork();
  if(pid < 0){
    report("sigchld", 0);
    return;
  }
  if(pid == 0)
    exit();
  wait();
  sleep(2);
  report("sigchld", got == SIGCHLD);
}

int
main(void)
{
  sigprocmasktest();
  sigactiontest();
  killtest();
  sigreturntest();
  handlertest();
  forkhandlertest();
  terminatetest();
  ignoretest();
  stoptest();
  conttest();
  sigchldtest();
  exit();
}