# xv6 Lottery Scheduler (CS380)

This project replaces xv6's round-robin CPU scheduler with a **lottery scheduler**. Each process holds a number of tickets. On every time slice the kernel draws a random ticket, and the process holding it runs. Processes with more tickets win more often, so they get a proportionally larger share of the CPU.

Based on the OSTEP project [`scheduling-xv6-lottery`](https://github.com/remzi-arpacidusseau/ostep-projects/tree/master/scheduling-xv6-lottery), built on the x86 version of xv6 (MIT license, see `LICENSE`).

**Team:** Melissa W., Ryan F.

![Lottery scheduler graph](lottery_graph.png)

## Required change (Change A)

> New processes start with **10 tickets** instead of 1.

This is set in `allocproc()` in `proc.c`, which runs for every new process. A child created by `fork()` still inherits its parent's ticket count, as the spec requires.

## New system calls

| System call | Description | Returns |
| --- | --- | --- |
| `int settickets(int number)` | Sets the calling process's ticket count. | `0` on success, `-1` if `number < 1` (old count kept) |
| `int getpinfo(struct pstat *ps)` | Fills `ps` with the in-use flag, tickets, PID and ticks for every slot in the process table. | `0` on success, `-1` for a NULL or invalid pointer |

`struct pstat` is defined in `pstat.h`, exactly as given in the project spec.

## How the scheduler works

On each pass through `scheduler()` in `proc.c`:

1. Add up the tickets of every `RUNNABLE` process.
2. Pick a random number `winner` between `0` and `total - 1`, using an xorshift pseudo-random number generator (`lottery_rand()`).
3. Walk the process table again, keeping a running sum of tickets. The first runnable process whose running sum exceeds `winner` wins.
4. Run the winner for one time slice and add 1 to its `ticks` count.

## Building and running

These commands run in a Linux terminal (Ubuntu, or WSL Ubuntu on Windows).

Install the tools (once):

```bash
sudo apt update
sudo apt install -y build-essential gcc-multilib qemu-system-x86 python3-matplotlib
```

Build and boot xv6 on a single CPU:

```bash
chmod +x sign.pl vectors.pl
make clean
make qemu-nox CPUS=1
```

To quit QEMU, press **Ctrl+A**, release, then press **X**.

At the xv6 `$` prompt:

- **`ps`** lists every process with its PID, tickets and ticks. Right after boot, each one shows **10** tickets (Change A).
- **`lotterytest`** runs the edge-case tests, then starts three CPU-bound processes with 30, 20 and 10 tickets and prints 200 samples of their ticks as CSV (about 100 seconds).

## Testing

`lotterytest` checks each case against its expected value. All of them pass:

| Test | Expected | Result |
| --- | --- | --- |
| Default tickets for a new process (Change A) | 10 | ✅ |
| `settickets(0)`, `settickets(-1)`, `settickets(-1000)` | -1 | ✅ |
| `settickets(37)`, `settickets(1000)` read back with `getpinfo()` | 0, same value | ✅ |
| Failed `settickets(0)` on a 42-ticket process | still 42 | ✅ |
| `getpinfo(NULL)`, `getpinfo(bad pointer)` | -1 | ✅ |
| Child inherits 25 tickets on `fork()` | 25 | ✅ |

Over **5 runs of 200 samples**, processes with 30 : 20 : 10 tickets were scheduled about **5148 : 3414 : 1715** times, a ratio of **3.00 : 1.99 : 1.00**. Raw results are in [`Lotterytest_5_runs/`](Lotterytest_5_runs).

## Graph

1. Run `lotterytest` in xv6 and copy its CSV output (from the `sample,A(30),B(20),C(10)` header down) into `lottery.csv`.
2. Quit QEMU and run:

   ```bash
   python3 plot.py
   ```

This writes `lottery_graph.png`. With tickets in a 30:20:10 ratio, the three lines climb at roughly a 3:2:1 rate.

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
| `lotterytest.c` | **New.** Edge-case tests, then the 30/20/10 scheduling test |
| `Makefile` | Added `_ps` and `_lotterytest` to `UPROGS` |
| `plot.py` | **New.** Draws the graph from `lottery.csv` |

## Known limitations

- The random number generator always starts from the same seed, so runs after a fresh boot give nearly identical results. This makes tests reproducible, but the lottery isn't truly random between boots.
- `settickets()` has no upper limit. If runnable processes together hold more than about 2.1 billion tickets, the ticket total overflows and scheduling becomes incorrect.
- `ticks` counts how many times a process was chosen to run, not exact CPU time.

## Team

- **Melissa W.:** kernel and user code: the system calls, the lottery scheduler and random number generator, ticket inheritance on `fork()`, Change A, `ps`, `lotterytest` and `plot.py`.
- **Ryan F.:** testing: the `settickets()` edge-case tests and the 5-run, 200-sample results.
