# CS-333 project: `waitpid` system call for xv6

| | |
|---|---|
| Course | CS-333 Operating Systems, Fall 2026, NUST SEECS |
| Section | CS14C |
| Group | Gp-C6 |
| Module | 16. waitpid system call |
| Members | Maryam Riaz (521875), Zaina Zia (501113) |
| Base source | https://github.com/mit-pdos/xv6-riscv |
| Base commit | `fa2ddcb7ca87a77af579380a6eafd5aff163b44f` |

`int waitpid(int pid, int *status)` waits for one chosen child. It returns the
child's PID, or -1 if the PID is not a child of the caller (or was already
reaped). See `docs/GUIDE.md` for the design, results and explanations.

The file `README` (no extension) is the original xv6 README. The build copies
it into the xv6 disk image, so it must stay.

## Build environment

- Ubuntu 24.04 on WSL2
- riscv64-linux-gnu-gcc 13.3.0
- QEMU 8.2.2 (`qemu-system-riscv64`)
- GNU Make 4.3

Install on Ubuntu 24.04:

    sudo apt install build-essential bc perl gcc-riscv64-linux-gnu qemu-system-misc

## Build and run

    make clean
    make qemu            # 3 CPUs
    make qemu CPUS=1     # 1 CPU, for the measurements

To leave QEMU, press Ctrl-A and then X.

## Tests (type these at the xv6 `$` prompt)

| Command | What it does |
|---|---|
| `waitpidtest` | All tests, with expected and actual values |
| `waitpidtest zombie` | Demo: press Ctrl-P when told, to see the zombie |
| `waitbench order` | Exit order against reap order |
| `waitbench spin` | Blocking parent against spinning parent |
| `usertests` | The original xv6 tests (takes several minutes) |

The same tests can run from Linux without typing in xv6:

    python3 tools/run-xv6.py --until 'WAITPIDTEST PASSED' waitpidtest
    python3 tools/run-xv6.py --cpus 1 --until 'WAITBENCH DONE' waitbench spin

Saved output from our runs is in `results/`.
