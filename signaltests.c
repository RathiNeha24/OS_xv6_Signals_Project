#include "types.h"
#include "user.h"
#include "signals.h"

volatile int got, cnt;
void report(char *name, int ok) {
  if(ok)
    printf(1, "%s passed\n", name);
  else
    printf(1, "%s failed\n", name);
}

void h_got(int s) { got = s; }
void h_cnt(int s) { cnt++; }

int setsig(int sig, void (*h)(int)) {
  struct sigaction sa, old;
  sa.handler = h;
  return sigaction(sig, &sa, &old);
}

#define DFL(s) setsig((s), (void (*)(int))SIG_DFL)
#define IGN(s) setsig((s), (void (*)(int))SIG_IGN)


void resetall(void) {
  int i;
  for(i = 0; i < NSIG; i++){
    if(i != SIGKILL && i != SIGSTOP)
      DFL(i);
  }
  sigprocmask(SIG_UNBLOCK, (1 << NSIG) - 1);
  got = -1;
  cnt = 0;
}

int died(int sig, int how) {
  int fds[2], pid, n;
  char c;

  if(pipe(fds) < 0)
    return -1;
  pid = fork();
  if(pid == 0){
    close(fds[0]);
  if(how == 1)
      IGN(sig);
    kill(getpid(), sig);
    sleep(3);
    write(fds[1], "S", 1);
    exit();
  }
  close(fds[1]);
  n = read(fds[0], &c, 1);
  close(fds[0]);
  wait();
return n == 0;
}


int startjob(int *fds, int n) {
  int pid, i;

  if(pipe(fds) < 0)
    return -1;
  pid = fork();
  if(pid == 0){
    close(fds[0]);
    for(i = 0; n == 0 || i < n; i++){
      sleep(2);
      write(fds[1], "x", 1);
    }
    exit();
  }
  close(fds[1]);
  return pid;
}

void waitbytes(int fd, int n) {
  char c;
  while(n-- > 0)
    read(fd, &c, 1);
}

int readbytes(int fd) {
  char buf[64];
  int n, total = 0;

  while((n = read(fd, buf, sizeof(buf))) > 0)
    total += n;
  return total;
}

void sigactiontest(void) {
struct sigaction a, o;
int ok = 1;
  resetall();
  a.handler = h_got;
  if(sigaction(SIGUSR1, &a, &o) != 0)
    ok = 0;
  if((uint)o.handler != SIG_DFL)
    ok = 0;
  a.handler = h_cnt;
  sigaction(SIGUSR1, &a, &o);
  if((uint)o.handler != (uint)h_got)
    ok = 0;
  if(setsig(99, h_got) >= 0)
    ok = 0;
  if(setsig(SIGKILL, h_got) >= 0)
    ok = 0;
  if(setsig(SIGSTOP, h_got) >= 0)
    ok = 0;
 report("sigaction", ok);
}

void killtest(void) {
  int ok = 1;

  resetall();
  if(kill(getpid(), 99) >= 0)
    ok = 0;
  if(kill(9999, SIGUSR1) >= 0)
    ok = 0;
  IGN(SIGUSR1);
  if(kill(getpid(), SIGUSR1) != 0)
    ok = 0;
report("kill", ok);
}

void sigreturntest(void) {
  int ok = 1;
  resetall();
  if(sigreturn() >= 0)
    ok = 0;
  report("sigreturn", ok);
}

void handlertest(void) {
  int ok = 1, a = 11, b = 22, c = 33, r, i;
  resetall();
  setsig(SIGUSR1, h_got);
  kill(getpid(), SIGUSR1);
  if(got != SIGUSR1)
    ok = 0;
  setsig(SIGUSR1, h_cnt);
  r = kill(getpid(), SIGUSR1);
  if(r != 0)
    ok = 0;
  if(a != 11 || b != 22 || c != 33)
    ok = 0;
  cnt = 0;
  for(i = 0; i < 200; i++)
    kill(getpid(), SIGUSR1);
  if(cnt != 200)
    ok = 0;
report("handler", ok);
}

void sigprocmasktest(void) {
  int before, fds[2], pid, ok = 1;
  char c;

  resetall();
  setsig(SIGUSR1, h_cnt);
  if(sigprocmask(SIG_BLOCK, 1 << SIGUSR1) != 0)
    ok = 0;
  kill(getpid(), SIGUSR1);
  if(cnt != 0)
    ok = 0;
  sigprocmask(SIG_UNBLOCK, 1 << SIGUSR1);
  if(cnt != 1)
    ok = 0;

  before = cnt;
  sigprocmask(SIG_BLOCK, 1 << SIGUSR1);
  kill(getpid(), SIGUSR1);
  kill(getpid(), SIGUSR1);
  kill(getpid(), SIGUSR1);
  sigprocmask(SIG_UNBLOCK, 1 << SIGUSR1);
  if(cnt != before + 1)
    ok = 0;
  if(sigprocmask(5, 1 << SIGUSR1) != -1)
    ok = 0;

  if(pipe(fds) < 0){
    report("sigprocmask", 0);
  return;
  }
  pid = fork();
  if(pid == 0){
    close(fds[0]);
    sigprocmask(SIG_BLOCK, (1 << NSIG) - 1);
    write(fds[1], "r", 1);
    while(1)
    ;
  }
  close(fds[1]);
read(fds[0], &c, 1);
  kill(pid, SIGKILL);
  if(wait() != pid)
    ok = 0;
  close(fds[0]);
  report("sigprocmask", ok);
}

void defaulttest(void) {
  int ok = 1;
  resetall();
  if(died(SIGTERM, 0) != 1)
    ok = 0;
  if(died(SIGUSR1, 0) != 1)
    ok = 0;
  if(died(SIGCHLD, 0) != 0)
    ok = 0;
  if(died(SIGCONT, 0) != 0)
    ok = 0;
report("default action", ok);
}

void ignoretest(void) {
  int ok = 1;
  resetall();
  if(died(SIGUSR1, 1) != 0)
    ok = 0;
  if(died(SIGTERM, 1) != 0)
    ok = 0;
  report("SIG_IGN", ok);
}

int bytes_after_stop(int docont) {
  int fds[2], pid, i, total;
  char c;

  if(pipe(fds) < 0)
    return -1;
  pid = fork();
  if(pid == 0){
    close(fds[0]);
    while(1){
      sleep(2);
      write(fds[1], "x", 1);
    }
  }
  close(fds[1]);
  for(i = 0; i < 3; i++)
    read(fds[0], &c, 1);
  kill(pid, SIGSTOP);
  sleep(30);
  if(docont){
    kill(pid, SIGCONT);
    sleep(30);
  }
  kill(pid, SIGKILL);
  if(wait() != pid){
    close(fds[0]);
    return -1;
  }
  total = readbytes(fds[0]);
  close(fds[0]);
  return total;
}

void stopconttest(void) {
  int stopped, resumed;

  resetall();
  stopped = bytes_after_stop(0);
  resumed = bytes_after_stop(1);
report("stop/continue", stopped >= 0 && stopped <= 2 && resumed >= 8);
}

void sigchldtest(void) {
  int i, pid;

  resetall();
  setsig(SIGCHLD, h_cnt);
  for(i = 0; i < 3; i++){
    pid = fork();
    if(pid == 0)
      exit();
    wait();
  }
  report("sigchld", cnt == 3);
}

void ctrlztest(void) {
  int fds[2], pid, ok = 1;
  resetall();
  setsig(SIGCHLD, h_cnt);
  pid = startjob(fds, 0);
  if(pid < 0){
    report("ctrl-z", 0);
    return;
  }
  waitbytes(fds[0], 3);
  kill(pid, SIGSTOP);
  sleep(10);
  kill(pid, SIGCONT);
  sleep(10);
  if(cnt != 0)
    ok = 0;
  kill(pid, SIGKILL);
  if(wait() != pid)
    ok = 0;
  sleep(2);
  if(cnt != 1)
    ok = 0;
  readbytes(fds[0]);
  close(fds[0]);
  report("ctrl-z", ok);
}

void bgtest(void) {
  int fds[2], pid, ok = 1, start;
  resetall();
  pid = startjob(fds, 6);
  if(pid < 0){
    report("bg", 0);
    return;
  }
  start = uptime();
  waitbytes(fds[0], 3);
  sleep(2);
  if(uptime() - start < 2)
    ok = 0;
  if(wait() != pid)
    ok = 0;
  if(readbytes(fds[0]) != 3)
    ok = 0;
  close(fds[0]);
  report("bg", ok);
}

void bgfgtest(void) {
  int fds[2], pid, ok = 1;
  resetall();
  pid = startjob(fds, 10);
  if(pid < 0){
    report("bg then fg", 0);
    return;
  }
  waitbytes(fds[0], 2);
  kill(pid, SIGSTOP);
  sleep(10);
  kill(pid, SIGCONT);
  waitbytes(fds[0], 3);
  kill(pid, SIGSTOP);
  sleep(10);
  kill(pid, SIGCONT);
  if(wait() != pid)
    ok = 0;
  if(readbytes(fds[0]) != 5)
    ok = 0;
  close(fds[0]);
  report("bg then fg", ok);
}

void pausetest(void) {
  int fds[2], pid, ok = 1;
  char c = 'n';

  resetall();
  setsig(SIGUSR1, h_cnt);
  if(pipe(fds) < 0){
    report("pause", 0);
    return;
  }
  pid = fork();
  if(pid == 0){
    close(fds[0]);
    write(fds[1], "r", 1);
    while(cnt == 0)
      pause();
    c = cnt == 1 ? 'y' : 'n';
    write(fds[1], &c, 1);
    exit();
  }
  close(fds[1]);
  read(fds[0], &c, 1);
  sleep(5);
  kill(pid, SIGUSR1);
  c = 'n';
  read(fds[0], &c, 1);
  wait();
  close(fds[0]);
  if(c != 'y')
    ok = 0;
  report("pause", ok);
}

void execchild(int fd) {
  kill(getpid(), SIGUSR1);
  sleep(2);
  write(fd, "y", 1);
  exit();
}

int execsurvives(int ignore) {
  int fds[2], pid, n;
  char c, num[2];
  char *argv[4];

  if(pipe(fds) < 0)
    return 0;
  pid = fork();
  if(pid == 0){
    close(fds[0]);
    if(ignore)
      IGN(SIGUSR1);
    else
      setsig(SIGUSR1, h_cnt);
    num[0] = '0' + fds[1];
    num[1] = 0;
    argv[0] = "signaltests";
    argv[1] = "exec";
    argv[2] = num;
    argv[3] = 0;
    exec("signaltests", argv);
    exit();
  }
  close(fds[1]);
  n = read(fds[0], &c, 1);
  close(fds[0]);
  wait();
  return n == 1;
}

void exectest(void) {
  int ok = 1;
  resetall();
  if(execsurvives(1) != 1)
    ok = 0;
  if(execsurvives(0) != 0)
    ok = 0;
  report("exec", ok);
}

void fgtest(void) {
  int fds[2], pid, ok = 1;
  resetall();
  pid = startjob(fds, 8);
  if(pid < 0){
    report("fg", 0);
    return;
  }
  waitbytes(fds[0], 2);
  kill(pid, SIGSTOP);
  sleep(20);
  kill(pid, SIGCONT);
  if(wait() != pid)
    ok = 0;
  if(readbytes(fds[0]) != 6)
    ok = 0;
  close(fds[0]);
  report("fg", ok);
}

int main(int argc, char *argv[]) {
  if(argc == 3 && strcmp(argv[1], "exec") == 0)
    execchild(argv[2][0] - '0');

  sigactiontest();
  killtest();
  sigreturntest();
  handlertest();
  sigprocmasktest();
  defaulttest();
  ignoretest();
  stopconttest();
  sigchldtest();
  pausetest();
  exectest();
  bgtest();
  ctrlztest();
  fgtest();
  bgfgtest();
  exit();
}