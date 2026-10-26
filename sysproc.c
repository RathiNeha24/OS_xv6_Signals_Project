#include "types.h"
#include "x86.h"
#include "defs.h"
#include "date.h"
#include "param.h"
#include "memlayout.h"
#include "mmu.h"
#include "proc.h"

int
sys_fork(void)
{
  return fork();
}

int
sys_exit(void)
{
  exit();
  return 0;  // not reached
}

int
sys_wait(void)
{
  return wait();
}

int
sys_kill(void)
{
  int pid, signum;

  if(argint(0, &pid) < 0)
    return -1;
  if(argint(1, &signum) < 0)
    return -1;
  return kill(pid, signum);
}

int
sys_getpid(void)
{
  return myproc()->pid;
}

int
sys_sbrk(void)
{
  int addr;
  int n;

  if(argint(0, &n) < 0)
    return -1;
  addr = myproc()->sz;
  if(growproc(n) < 0)
    return -1;
  return addr;
}

int
sys_sleep(void)
{
  int n;
  uint ticks0;

  if(argint(0, &n) < 0)
    return -1;
  acquire(&tickslock);
  ticks0 = ticks;
  while(ticks - ticks0 < n){
    if(myproc()->killed){
      release(&tickslock);
      return -1;
    }
    sleep(&ticks, &tickslock);
  }
  release(&tickslock);
  return 0;
}

// return how many clock tick interrupts have occurred
// since start.
int
sys_uptime(void)
{
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}

int
sys_sigaction(void)
{
  int signum;
  struct sigaction *sa;
  struct sigaction *oldsa;
  struct proc *p = myproc();
  int sa_int, oldsa_int;

  if(argint(0, &signum) < 0)
    return -1;

  if(argint(1, &sa_int) < 0 || argint(2, &oldsa_int) < 0)
    return -1;

  if(signum < 0 || signum >= NSIG)
    return -1;

  if(signum == SIGKILL || signum == SIGSTOP)
    return -1;

  if(oldsa_int != 0){
    if(argptr(2, (char**)&oldsa, sizeof(*oldsa)) < 0)
      return -1;
    *oldsa = p->sigactions[signum];
  }
  if(sa_int != 0){
    if(argptr(1, (char**)&sa, sizeof(*sa)) < 0)
      return -1;
    p->sigactions[signum] = *sa;
  }

  return 0;
}

int
sys_sigreturn(void)
{
  struct proc *p = myproc();

  if(!p->handler)
    return -1;

  memmove(p->tf, p->sig_tf, sizeof(struct trapframe));
  p->sigmask = p->saved_mask;
  p->handler = 0;

  return p->tf->eax;
}

int
sys_sigprocmask(void)
{
  int how;
  int mask;
  struct proc *p = myproc();

  if(argint(0, &how) < 0)
    return -1;
  if(argint(1, &mask) < 0)
    return -1;

  if(mask < 0 || mask >= (1 << NSIG))
    return -1;

  mask = mask & ~((1 << SIGKILL) | (1 << SIGSTOP));

  if(how == SIG_BLOCK)
    p->sigmask = p->sigmask | mask;
  else if(how == SIG_UNBLOCK)
    p->sigmask = p->sigmask & ~mask;
  else
    return -1;

  return 0;
}

int
sys_pause(void)
{
  struct proc *p = myproc();
  int i;

  acquire(&tickslock);
  while(1){
    if(p->killed){
      release(&tickslock);
      return -1;
    }
    for(i = 0; i < NSIG; i++){
      if((p->pendingsig & (1 << i)) == 0)
        continue;
      if(p->sigmask & (1 << i))
        continue;
      if((uint)p->sigactions[i].handler == SIG_DFL && (i == SIGCONT || i == SIGCHLD || i == SIGVTALRM))
        continue;
      if((uint)p->sigactions[i].handler == SIG_IGN)
        continue;
      release(&tickslock);
      return -1;
    }
    sleep(&ticks, &tickslock);
  }
}

int
sys_setfgpid(void)
{
  int pid;
  if(argint(0, &pid) < 0)
    return -1;
  foreground_pid = pid;
  return 0;
}
