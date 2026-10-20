#include "types.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "mmu.h"
#include "proc.h"
#include "x86.h"
#include "traps.h"
#include "spinlock.h"

extern char invoke_sigret_start[];
extern char invoke_sigret_end[];

// Interrupt descriptor table (shared by all CPUs).
struct gatedesc idt[256];
extern uint vectors[];  // in vectors.S: array of 256 entry pointers
struct spinlock tickslock;
uint ticks;

void
tvinit(void)
{
  int i;

  for(i = 0; i < 256; i++)
    SETGATE(idt[i], 0, SEG_KCODE<<3, vectors[i], 0);
  SETGATE(idt[T_SYSCALL], 1, SEG_KCODE<<3, vectors[T_SYSCALL], DPL_USER);

  initlock(&tickslock, "time");
}

void
idtinit(void)
{
  lidt(idt, sizeof(idt));
}


void check_pending_signals(struct trapframe *);

//PAGEBREAK: 41
void
trap(struct trapframe *tf)
{
  if(tf->trapno == T_SYSCALL){
    if(myproc()->killed)
      exit();
    myproc()->tf = tf;
    syscall();
    if(myproc()->killed)
      exit();
    if(myproc() && (tf->cs & 3) == DPL_USER)
      check_pending_signals(tf);
    if(myproc()->killed)
      exit();
    return;
  }

  switch(tf->trapno){
  case T_IRQ0 + IRQ_TIMER:
    if(cpuid() == 0){
      acquire(&tickslock);
      ticks++;
      wakeup(&ticks);
      release(&tickslock);
    }
    lapiceoi();
    break;
  case T_IRQ0 + IRQ_IDE:
    ideintr();
    lapiceoi();
    break;
  case T_IRQ0 + IRQ_IDE+1:
    // Bochs generates spurious IDE1 interrupts.
    break;
  case T_IRQ0 + IRQ_KBD:
    kbdintr();
    lapiceoi();
    break;
  case T_IRQ0 + IRQ_COM1:
    uartintr();
    lapiceoi();
    break;
  case T_IRQ0 + 7:
  case T_IRQ0 + IRQ_SPURIOUS:
    cprintf("cpu%d: spurious interrupt at %x:%x\n",
            cpuid(), tf->cs, tf->eip);
    lapiceoi();
    break;

  //PAGEBREAK: 13
  default:
    if(myproc() == 0 || (tf->cs&3) == 0){
      // In kernel, it must be our mistake.
      cprintf("unexpected trap %d from cpu %d eip %x (cr2=0x%x)\n",
              tf->trapno, cpuid(), tf->eip, rcr2());
      panic("trap");
    }
    // In user space, assume process misbehaved.
    cprintf("pid %d %s: trap %d err %d on cpu %d "
            "eip 0x%x addr 0x%x--kill proc\n",
            myproc()->pid, myproc()->name, tf->trapno,
            tf->err, cpuid(), tf->eip, rcr2());
    myproc()->killed = 1;
  }

  // Force process exit if it has been killed and is in user space.
  // (If it is still executing in the kernel, let it keep running
  // until it gets to the regular system call return.)
  if(myproc() && myproc()->killed && (tf->cs&3) == DPL_USER)
    exit();

  // Force process to give up CPU on clock tick.
  // If interrupts were on while locks held, would need to check nlock.
  if(myproc() && myproc()->state == RUNNING &&
     tf->trapno == T_IRQ0+IRQ_TIMER)
    yield();

  // Check if the process has been killed since we yielded
  if(myproc() && myproc()->killed && (tf->cs&3) == DPL_USER)
    exit();
  
  if(myproc() && (tf->cs&3) == DPL_USER)
    check_pending_signals(tf);
  if(myproc() && myproc()->killed && (tf->cs&3) == DPL_USER)
    exit();

}

void
default_action(int sig)
{
  switch(sig){
  case SIGTERM: case SIGKILL: case SIGUSR1: case SIGINT:
    sigdefault_term(); break;
  case SIGSEGV: case SIGILL:
    sigdefault_dump(); break;
  case SIGSTOP:
    sigdefault_stop(); break;
  default:
    sigdefault_ign(); break;
  }
}

void
check_pending_signals(struct trapframe *tf)
{
  struct proc *p = myproc();
  int i;
  uint ret, h;

  if(p == 0){
    return;
  }
  for(i = 0; i < NSIG; i++){
    if((p->pendingsig & (1 << i)) && !(p->sigmask & (1 << i))){
      h = (uint)p->sigactions[i].handler;
      if(h != SIG_DFL && h != SIG_IGN && p->handler)
        continue;

      p->pendingsig &= ~(1 << i);

      if(h == SIG_IGN)
        continue;
      if(h == SIG_DFL){
        default_action(i);
        if(p->killed)
          return;
        continue;
      }
        memmove(p->sig_tf, tf, sizeof(struct trapframe));
      p->saved_mask = p->sigmask;
      p->sigmask = ~((1 << SIGKILL) | (1 << SIGSTOP));
      p->handler = 1;

        uint sigret_size = invoke_sigret_end - invoke_sigret_start;
        tf->esp -= sigret_size;

        if(copyout(p->pgdir, tf->esp,
           invoke_sigret_start, sigret_size) < 0){
            p->killed = 1;
  return;
}
      ret = tf->esp;

tf->esp -= 4;
if(copyout(p->pgdir, tf->esp, (char*)&i, 4) < 0){
  p->killed = 1;
  return;
}

tf->esp -= 4;
if(copyout(p->pgdir, tf->esp, (char*)&ret, 4) < 0){
  p->killed = 1;
  return;
}
tf->eip = h;
  return;
    }
  }
}
