#include "signals.h"
#include "types.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "mmu.h"
#include "x86.h"
#include "proc.h"


int *
sigdefault_term(void)
{
  struct proc *currproc = myproc();
  terminate(currproc->pid);
  return 0;
}

int *
sigdefault_stop(void)
{
  stop();
  return 0;
}

int *
sigdefault_dump(void)
{
  struct proc *currproc = myproc();
  cprintf("segmentation fault : core dumped\n");
  terminate(currproc->pid);
  return 0;
}

int *
sigdefault_ign(void)
{
 cprintf("signal ignored\n");
 return 0;
}