# How to give the live demo

The demo is part of slide 6 and takes about 2 minutes. An individual viva follows it.
You show two things: all the tests pass, and `waitpid` reaps only the child we choose.

## 1. Before your turn

Open Ubuntu on the laptop and type:

```sh
. ~/xv6-toolchain/env.sh
cd ~/os-build/final
make qemu
```

Wait for the `$` prompt. Leave the window open behind the slides, with large text.

## 2. Show that the tests pass

Type `waitpidtest` and press Enter. Lines of PASS appear, ending with:

```
WAITPIDTEST PASSED: 56 checks
```

Say: "Each line shows the expected and the actual value. All 56 checks pass."

## 3. Show the zombie

Type `waitpidtest zombie` and press Enter. Press **Ctrl-P** each time a `DEMO` line appears.
Ctrl-P prints the process table. You have about 8 seconds at DEMO 1 and DEMO 2, and about 14 at DEMO 3.

| Line | What you see | What to say |
|---|---|---|
| DEMO 1 | One child is marked `zombie` | "This child has exited, but the parent has not reaped it yet." |
| DEMO 2 | The zombie is gone. The other child is still there. | "`waitpid` reaped only the child we chose." |
| DEMO 3 | The parent is in `sleep` | "The parent is blocked, waiting for the second child." |

It ends with `DEMO END`. The process numbers may differ from the slide. Read out the ones on your screen.

To leave xv6, press **Ctrl-A**, let go, then press **X**.

## 4. If you are asked to show the code

| File | What to show |
|---|---|
| `kernel/proc.c` | `kwaitpid()`, the main code |
| `kernel/sysproc.c` | `sys_waitpid()`, which reads the arguments |
| `user/waitpidtest.c` | The tests |

## 5. If something goes wrong

- **You missed a Ctrl-P:** wait for `DEMO END`, then run `waitpidtest zombie` again.
- **xv6 does not respond:** press Ctrl-A, then X, and run `make qemu` again.
- **`make` cannot find the compiler or QEMU:** run `. ~/xv6-toolchain/env.sh` again in that window.
- **Nothing works:** use the output on slide 6, or the saved runs `results/waitpidtest-cpus3.log` and `results/zombie-demo.log`.

## 6. Checklist

- [ ] Both members have practised the whole demo
- [ ] Laptop charged, and charger packed
- [ ] xv6 is at the `$` prompt before the talk starts
- [ ] Slides and the three code files are open
- [ ] Each member can explain the code, their own contribution and how AI was used

The demo does not need the internet. Likely viva questions are in `docs/GUIDE.md`, section 10.
