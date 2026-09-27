#include "types.h"
#include "stat.h"
#include "user.h"
#include "signals.h"

int
main(int argc, char **argv)
{
  int i;

  if(argc < 2){
    printf(2, "usage: kill pid...\n");
    exit();
  }
  //send sigkill to every pid the user typed in
  for(i=1; i<argc; i++)
    kill(atoi(argv[i]), SIGKILL);
  exit();
}
