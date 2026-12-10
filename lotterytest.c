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
  printf(1, "After settickets(0) on a 42-ticket process: readback %d (expect 42)\n", t);
  if(t != 42) printf(1, " Fail\n");

  printf(1, "set_tickets_test: end\n");
}

static void getpinfo_checks(void){
  int r;

  printf(1, "getpinfo_test: start\n");

  r = getpinfo(0);
  printf(1, "getpinfo(NULL) to %d (expect -1)\n", r);
  if(r != -1) printf(1, " Fail\n");

  r = getpinfo((struct pstat*)0x7FFFF000);
  printf(1, "getpinfo(bad pointer) to %d (expect -1)\n", r);
  if(r != -1) printf(1, " Fail\n");

  printf(1, "getpinfo_test: end\n");
}

static void fork_inherit_check(void){
  int pid;

  printf(1, "fork_inherit_test: start\n");
  settickets(25);
  pid = fork();
  if(pid == 0){
    int t = mytickets();
    printf(1, "child tickets %d (expect 25)\n", t);
    if(t != 25) printf(1, " Fail\n");
    exit();
  }
  wait();
  printf(1, "fork_inherit_test: end\n");
}

int
main(int argc, char *argv[])
{
  int tix[3] = {30, 20, 10};
  int pids[3];
  int t[3];
  int i, j, s;
  struct pstat ps;

  printf(1, "default tickets %d (expect 10, Change A)\n", mytickets());
  set_tickets_checks();
  getpinfo_checks();
  fork_inherit_check();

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
  for(s = 1; s <= 200; s++){ // 200 samples used for the 5-run test; use 20 for a quick demo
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