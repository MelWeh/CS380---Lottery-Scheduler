#include "types.h"
#include "stat.h"
#include "user.h"
#include "pstat.h"

static int mytickets(void){
  struct pstat ps;
  int i;

  if(getpinfo(&ps) < 0){
    return -1;
  }
  for (i = 0; i < NPROC; i++){
    if (ps.inuse[i] && ps.pid[i] == getpid()){
      return ps.tickets[i];
    }
  }
  return -1;
}

static void set_tickets_checks(void){
  int r, t;

  printf(1, "set_tickets_test: start\n");

  r = settickets(0);
  printf(1, "settickets(0) to %d (expect -1)\n", r);
  if(r != -1) printf(1, " Fail\n");

  r = settickets(-1);
  printf(1, "settickets(-1) to %d (expect -1)\n", r);
  if(r != -1) printf(1, " Fail\n");
  
  r = settickets(-1000);
  printf(1, "settickets(-1000) to %d (expect -1)\n", r);
  if(r != -1) printf(1, " Fail\n");

  r = settickets(37);
  t = mytickets();
  printf(1, "settickets(37) to %d, readback %d (expect 0, 37)\n", r, t);
  if(r != 0 || t != 37) printf(1, " Fail\n");

  r = settickets(1000);
  t = mytickets();
  printf(1, "settickets(1000) to %d, readback %d (expect 0, 1000)\n", r, t);
  if(r != 0 || t != 1000) printf(1, " Fail\n");

  r = settickets(42);
  r = settickets(0);
  t = mytickets();
  printf(1, "After settickets(0) on a 42-ticket process: readback %d (exxpect 42)\n", t);
  if(t != 42) printf(1, " Fail\n");

  printf(1, "set_tickets_test: end\n");
}

int
main(int argc, char *argv[])
{
  int tix[3] = {30, 20, 10};
  int pids[3];
  int t[3];
  int i, j, s;
  struct pstat ps;

  set_tickets_checks();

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
  for(s = 1; s <= 200; s++){ // Set s <= 20 to s <= 200 for the 5 run test 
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