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
  myproc()->killed = 1;    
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
  cprintf("segmentation fault : core dumped\n");
  myproc()->killed = 1;       
}

int *
sigdefault_ign(void)
{
 return 0;
}