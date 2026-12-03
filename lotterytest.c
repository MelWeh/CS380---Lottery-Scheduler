#include "types.h"
#include "stat.h"
#include "user.h"
#include "pstat.h"

int
main(int argc, char *argv[])
{
  int tix[3] = {30, 20, 10};
  int pids[3];
  int t[3];
  int i, j, s;
  struct pstat ps;

  for(i = 0; i < 3; i++){
    pids[i] = fork();
    if(pids[i] < 0){
      printf(2, "fork failed\n");
      exit();
    }
    if(pids[i] == 0){
      volatile int x = 0;
      settickets(tix[i]);
      for(;;)
        x++;              // burn CPU forever
    }
  }

  printf(1, "sample,A(30),B(20),C(10)\n");
  for(s = 1; s <= 20; s++){
    sleep(50);
    if(getpinfo(&ps) < 0){
      printf(2, "getpinfo failed\n");
      break;
    }
    for(i = 0; i < 3; i++){
      t[i] = 0;
      for(j = 0; j < NPROC; j++)
        if(ps.inuse[j] && ps.pid[j] == pids[i])
          t[i] = ps.ticks[j];
    }
    printf(1, "%d,%d,%d,%d\n", s, t[0], t[1], t[2]);
  }

  for(i = 0; i < 3; i++)
    kill(pids[i]);
  for(i = 0; i < 3; i++)
    wait();
  exit();
}