CS380 - xv6 Lottery Scheduler
=============================

Team: Melissa Weitekamp, Ryan Fitzgerald

This project replaces xv6's round-robin CPU scheduler with a lottery
scheduler. Every process holds a number of tickets. On each time slice the
kernel draws a random ticket, and the process holding that ticket runs, so a
process with more tickets gets a proportionally larger share of the CPU.

Based on the OSTEP project "scheduling-xv6-lottery", built on the x86
version of xv6 (MIT license, see LICENSE).


1. HOW TO COMPILE
-----------------

Requirements: a Linux environment (Ubuntu, or WSL Ubuntu on Windows) with
gcc, make and QEMU. Install them with:

    sudo apt update
    sudo apt install -y build-essential gcc-multilib qemu-system-x86 python3-matplotlib

From the project's top folder (the one containing proc.c and Makefile):

    chmod +x sign.pl vectors.pl
    make clean
    make

The chmod step makes sure the two build scripts are executable. If they are
not, the build stops with "./sign.pl: Permission denied".


2. HOW TO RUN
-------------

Boot xv6 on a single CPU:

    make qemu-nox CPUS=1

At the xv6 "$" prompt, run:

    ps
        Lists every process with its PID, ticket count and ticks
        (the number of times it has been scheduled).

    lotterytest
        First runs the edge-case tests, printing each result next to the
        expected value. Then it starts three CPU-bound processes with 30, 20
        and 10 tickets and prints 200 samples of their ticks as CSV
        (one sample every 50 timer ticks, about 100 seconds in total).

        200 samples gives the 3:2:1 ratio time to settle, so the scheduler's
	    effect is clear; change "s <= 200" in lotterytest.c to a smaller number
	    for a quicker run.

To quit QEMU: press Ctrl+A, release, then press X.

To make the graph: copy lotterytest's CSV lines (from the
"sample,A(30),B(20),C(10)" header down) into lottery.csv, quit QEMU, and run:

    python3 plot.py

This writes lottery_graph.png.


3. REQUIRED CHANGE (Change A)
-----------------------------

New processes start with 10 tickets instead of 1.

This is set in allocproc() in proc.c, which runs for every new process. A
child created by fork() still inherits its parent's ticket count, as the
spec requires.

To check it: run "ps" right after boot. Every process, including init and sh,
shows 10 tickets. The first line of lotterytest's output also checks it:
"default tickets 10 (expect 10, Change A)".


4. WHAT WORKS
-------------

Everything in the spec works:

- settickets(int number): sets the caller's tickets; returns 0, or -1 if
  number is less than 1 (the old ticket count is kept).
- getpinfo(struct pstat *): fills in inuse, tickets, pid and ticks for every
  process table slot; returns 0, or -1 for a NULL or invalid pointer.
- struct pstat is defined in pstat.h exactly as given in the spec.
- Lottery scheduler in scheduler() in proc.c, using an xorshift pseudo-random
  number generator (lottery_rand()).
- Children inherit their parent's tickets on fork().
- Change A (10 default tickets).

Tested with lotterytest. All edge-case tests pass: settickets rejects 0, -1
and -1000; accepts 37 and 1000; getpinfo rejects NULL and a bad pointer; a
forked child inherits 25 tickets. Over 5 runs of 200 samples, processes with
30:20:10 tickets were scheduled about 5148 : 3414 : 1715 times, a ratio of
3.00 : 1.99 : 1.00. Results are in the Lotterytest_5_runs folder.

Files changed or added: pstat.h (new), proc.h, proc.c, defs.h, sysproc.c,
syscall.h, syscall.c, usys.S, user.h, Makefile, ps.c (new),
lotterytest.c (new), plot.py (new).


5. KNOWN BUGS
-------------

No known bugs in normal use. Known limitations:

- The random number generator always starts from the same seed, so runs
  after a fresh boot produce nearly identical results. This makes tests
  reproducible but means the lottery is not truly random between boots.
- settickets() has no upper limit. If runnable processes together hold more
  than about 2.1 billion tickets, the ticket total overflows and scheduling
  becomes incorrect.
- "ticks" counts how many times a process was chosen to run, not exact CPU
  time; a process that gives up the CPU early in its slice still counts one
  tick.


6. WHO DID WHAT
---------------

Melissa W.: Wrote the kernel and user code: the settickets and getpinfo
system calls, the lottery scheduler and random number generator, ticket
inheritance on fork(), Change A, pstat.h, ps, the original lotterytest
program, the getpinfo and fork-inheritance tests, and plot.py. Also set
up the shared repo and fixed the build-script permission bug.

Ryan F.: Tested the scheduler: wrote the settickets edge-case tests
in lotterytest, ran the 5-run, 200-sample test and recorded the results and
spreadsheet in Lotterytest_5_runs.
