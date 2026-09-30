#include "types.h"
#include "user.h"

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
  sigactiontest();
  exit();
}