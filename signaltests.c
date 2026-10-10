#include "types.h"
#include "user.h"
#include "signals.h"

void
sigtest(int sig)
{
  printf(1, "signal received\n");
}

void
sigactiontest(void)
{
  struct sigaction sa;
  struct sigaction oldsa;

  sa.handler = sigtest;

  if(sigaction(SIGUSR1, &sa, &oldsa) < 0)
    printf(1, "sigaction failed\n");
  else
    printf(1, "sigaction passed\n");
}

void
sigreturn_handler(void)
{
  sigreturn();
  exit();
}

int
main(void)
{
  int pid;

  pid = fork();
  if(pid == 0){
    sigactiontest();
    while(1)  {
      sleep(10);
      printf(1, "child resumed\n");
    }
  }
  else{
    sleep(20);
    printf(1, "sending signal\n");
    kill(pid, SIGUSR1);
    sleep(20);
    kill(pid, SIGKILL);
    wait();
  }

  exit();
}