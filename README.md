# xv6 Lottery Scheduler (CS380)

This project replaces xv6's round-robin CPU scheduler with a **lottery scheduler**. Each process holds a number of tickets. On every time slice the kernel draws a random ticket, and the process holding it runs. Processes with more tickets win more often, so they get a proportionally larger share of the CPU.

Based on the OSTEP project [`scheduling-xv6-lottery`](https://github.com/remzi-arpacidusseau/ostep-projects/tree/master/scheduling-xv6-lottery), built on the x86 version of xv6.

**Team:** Melissa W., Ryan F.

## Required change (Change A)

> New processes start with **10 tickets** instead of 1.

This is set in `allocproc()` in `proc.c`, which runs for every new process. A child created by `fork()` still inherits its parent's ticket count, so it only gets the default of 10 if the parent never changed its own tickets.

## New system calls

| System call | Description | Returns |
| --- | --- | --- |
| `int settickets(int number)` | Sets the calling process's ticket count. | `0` on success, `-1` if `number < 1` |
| `int getpinfo(struct pstat *ps)` | Fills `ps` with the in-use flag, tickets, PID and ticks for every slot in the process table. | `0` on success, `-1` for a bad or NULL pointer |

`struct pstat` is defined in `pstat.h`, exactly as given in the project spec.

## How the scheduler works

On each pass through `scheduler()` in `proc.c`:

1. Add up the tickets of every `RUNNABLE` process.
2. Pick a random number `winner` between `0` and `total - 1`, using an xorshift pseudo-random number generator (`lottery_rand()`).
3. Walk the process table again, keeping a running sum of tickets. The first runnable process whose running sum exceeds `winner` wins.
4. Run the winner for one time slice and add 1 to its `ticks` count.

## Files changed

| File | Change |
| --- | --- |
| `pstat.h` | **New.** `struct pstat` for `getpinfo()` |
| `proc.h` | Added `tickets` and `ticks` fields to `struct proc` |
| `proc.c` | Default of 10 tickets (Change A), ticket inheritance in `fork()`, random number generator, lottery `scheduler()`, `settickets()`, `getpinfo()` |
| `defs.h` | Kernel prototypes for `settickets` and `getpinfo` |
| `sysproc.c` | `sys_settickets()` and `sys_getpinfo()`: read and check the user arguments |
| `syscall.h`, `syscall.c` | System call numbers 22 and 23, and their entries in the system call table |
| `usys.S`, `user.h` | User-space stubs and prototypes |
| `ps.c` | **New.** User program listing PID, tickets and ticks |
| `lotterytest.c` | **New.** Runs three CPU-bound processes with 30, 20 and 10 tickets and prints their ticks as CSV |
| `Makefile` | Added `_ps` and `_lotterytest` to `UPROGS` |
| `plot.py` | **New.** Draws the graph from `lottery.csv` |

## Building and running

These commands run in a Linux terminal (WSL Ubuntu on Windows).

Install the tools (once):

```bash
sudo apt update
sudo apt install -y build-essential gcc-multilib gdb qemu-system-x86 git python3-matplotlib
```

Build and boot xv6 on a single CPU:

```bash
make clean
make qemu-nox CPUS=1
```

To quit QEMU, press **Ctrl+A**, release, then press **X**.

If the build fails with `./sign.pl: Permission denied`, run `chmod +x sign.pl vectors.pl`, then `make clean` and build again.

## Testing

At the xv6 `$` prompt:

- `ps` lists every process. Right after boot, each one shows **10** tickets, which confirms Change A.
- `lotterytest` prints 20 samples of cumulative ticks for the three test processes, as CSV.

## Graph

1. Run `lotterytest` in xv6 and copy its CSV output into `lottery.csv`.
2. Quit QEMU and run:

   ```bash
   python3 plot.py
   ```

This writes `lottery_graph.png`. With tickets in a 30:20:10 ratio, the three lines climb at roughly a 3:2:1 rate.

![Lottery scheduler graph](lottery_graph.png)
