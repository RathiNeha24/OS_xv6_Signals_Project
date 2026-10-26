#include "signals.h"
#include "types.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "mmu.h"
#include "x86.h"
#include "proc.h"


void
sigdefault_term(void)
{
  myproc()->killed = 1;
}

void
sigdefault_stop(void)
{
  stop();
}

void
sigdefault_dump(void)
{
  cprintf("segmentation fault : core dumped\n");
  myproc()->killed = 1;
}

void
sigdefault_ign(void)
{
}

