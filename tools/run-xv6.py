#!/usr/bin/env python3
"""Boot xv6 in QEMU, run one shell command, and log the console output.

  tools/run-xv6.py --until 'WAITPIDTEST PASSED' waitpidtest
  tools/run-xv6.py --cpus 1 --until 'WAITBENCH DONE' waitbench spin

Exits 0 only if the --until pattern appears at the start of a line, with
no panic and no line reporting FAIL.
Each run needs its own copy of the source tree, as QEMU writes to fs.img.
"""
import argparse
import os
import re
import select
import signal
import subprocess
import sys
import time

BAD = re.compile(r"^.*(panic:|FAIL|exec .* failed|unknown sys call).*$", re.M)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--cpus", type=int, default=3)
    ap.add_argument("--timeout", type=int, default=60)
    ap.add_argument("--until", required=True, help="regex for success")
    ap.add_argument("--ctrl-p", metavar="REGEX",
                    help="press Ctrl-P one second after each match")
    ap.add_argument("--log", help="write the console output here")
    ap.add_argument("command", nargs=argparse.REMAINDER)
    args = ap.parse_args()

    until = re.compile("^(?:%s)" % args.until, re.M)
    proc = subprocess.Popen(
        ["make", "-s", "qemu", "CPUS=%d" % args.cpus],
        stdin=subprocess.PIPE, stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT, start_new_session=True)
    out = ""
    sent = False
    presses = []     # times at which to press Ctrl-P
    matched = 0      # how many --ctrl-p matches were handled
    result = "timeout"
    deadline = time.time() + args.timeout

    def send(data):
        proc.stdin.write(data)
        proc.stdin.flush()

    try:
        while time.time() < deadline:
            ready, _, _ = select.select([proc.stdout], [], [], 0.1)
            if ready:
                data = os.read(proc.stdout.fileno(), 4096)
                if not data:
                    result = "qemu exited"
                    break
                out += data.decode("utf-8", "replace").replace("\r", "")
            if not sent and "init: starting sh\n$ " in out:
                send((" ".join(args.command) + "\n").encode())
                sent = True
            if args.ctrl_p:
                n = len(re.findall(args.ctrl_p, out))
                presses += [time.time() + 1] * (n - matched)
                matched = n
                if presses and time.time() >= presses[0]:
                    presses.pop(0)
                    send(b"\x10")
            complete = out[:out.rfind("\n") + 1]
            if BAD.search(complete):
                result = "failure reported: " + BAD.search(complete).group(0)
                break
            if until.search(complete):
                result = "ok"
                break
    finally:
        try:
            os.killpg(proc.pid, signal.SIGTERM)
        except ProcessLookupError:
            pass
        proc.wait()

    print(out)
    if args.log:
        with open(args.log, "w") as f:
            f.write(out)
    print("run-xv6: %s (CPUS=%d, %s)" %
          (result, args.cpus, " ".join(args.command)))
    return 0 if result == "ok" else 1


sys.exit(main())
