# `waitpid` system call for xv6

Semester project for CS-333 Operating Systems, Fall 2026, NUST SEECS.

| | |
|---|---|
| Group | Gp-C6, section CS14C |
| Module | 16. waitpid system call |
| Members | Maryam Riaz (521875), Zaina Zia (501113) |
| Base source | [mit-pdos/xv6-riscv](https://github.com/mit-pdos/xv6-riscv), commit `fa2ddcb7ca87a77af579380a6eafd5aff163b44f` |

xv6's `wait()` returns whichever child finishes first. This project adds a call
that waits for one chosen child:

```c
int waitpid(int pid, int *status);
```

- If the child is running, the parent sleeps until it exits.
- It returns the child's PID and stores the exit status in `status`.
- It returns -1 if the PID is not a child of the caller, or was already reaped.

## Build and run

Tested on Ubuntu 24.04 (WSL2) with riscv64-linux-gnu-gcc 13.3.0, QEMU 8.2.2 and
GNU Make 4.3. On Windows, clone and build inside the WSL file system.

```sh
sudo apt install build-essential bc perl gcc-riscv64-linux-gnu qemu-system-misc
make qemu            # 3 CPUs
make qemu CPUS=1     # 1 CPU, used for the measurements
```

To leave QEMU, press Ctrl-A and then X. Run `make clean` to remove built files.

## Tests

Type these at the xv6 `$` prompt:

| Command | What it does |
|---|---|
| `waitpidtest` | All our tests, with expected and actual values |
| `waitpidtest zombie` | Demo: press Ctrl-P when told, to see the zombie |
| `waitbench order` | Compares exit order with reap order |
| `waitbench spin` | Compares a sleeping parent with a busy-waiting one |
| `usertests` | xv6's original tests (takes several minutes) |

Or run one from Linux and check the result automatically:

```sh
python3 tools/run-xv6.py --until 'WAITPIDTEST PASSED' waitpidtest
python3 tools/run-xv6.py --cpus 1 --until 'WAITBENCH DONE' waitbench spin
```

## Where things are

| Path | Contents |
|---|---|
| `kernel/proc.c` | `kwaitpid()`, the main code |
| `kernel/sysproc.c` | `sys_waitpid()`, which reads the arguments |
| `user/waitpidtest.c`, `user/waitbench.c` | Tests and measurements |
| `docs/GUIDE.md` | Design, decisions, results and viva questions |
| `results/` | Saved output from our runs |
| `tools/` | Test runner, figure script and guide checker |
| `submission/` | Report, slides and script (in the GitHub repository only) |

`README` (no extension) is the original xv6 README. The build copies it into the
xv6 disk image, so it must stay. xv6 is distributed under the terms in `LICENSE`.
