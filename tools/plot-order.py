#!/usr/bin/env python3
"""Draw docs/order.png from run 1 in results/waitbench-order.log."""
import pathlib
import re

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

ROOT = pathlib.Path(__file__).resolve().parent.parent
ROW = re.compile(r"ORDER run=1 call=(\w+) reap=(\d) child=(\w) "
                 r"exit_tick=(\d+) reap_tick=(\d+)")
BLUE, ORANGE, INK, MUTED = "#257de0", "#f47230", "#191919", "#666666"

rows = {}
for call, nth, child, end, reap in ROW.findall(
        (ROOT / "results/waitbench-order.log").read_text()):
    rows.setdefault(call, {})[child] = (int(nth), int(end), int(reap))

plt.rcParams.update({"font.family": "sans-serif", "font.size": 9})
fig, axes = plt.subplots(1, 2, figsize=(7.2, 2.3), sharey=True, sharex=True)
for ax, call, title in (
        (axes[0], "wait", "wait(): takes whichever child is done"),
        (axes[1], "waitpid", "waitpid(): asked for A, then B, then C")):
    for y, child in enumerate("ABC"):
        nth, end, reap = rows[call][child]
        ax.barh(y, end, height=0.42, color=BLUE, edgecolor="white",
                label="Running or sleeping" if y == 1 else None)
        if reap > end:
            ax.barh(y, reap - end, left=end, height=0.42, color=ORANGE,
                    edgecolor="white", label="Zombie" if y == 1 else None)
        ax.text(reap + 0.8, y, "reaped #%d" % nth, va="center", color=INK)
    ax.set_title(title, loc="left", fontsize=9.5, color=INK)
    ax.set_yticks(range(3), ["Child A", "Child B", "Child C"])
    ax.set_xlim(0, 42)
    ax.set_xticks(range(0, 31, 10))
    ax.set_xlabel("Ticks since the first fork", color=MUTED)
    ax.tick_params(length=0, colors=MUTED)
    ax.spines[["top", "right", "left"]].set_visible(False)
    ax.spines["bottom"].set_color("#cccccc")
axes[0].invert_yaxis()
handles, labels = axes[1].get_legend_handles_labels()
fig.legend(handles, labels, loc="upper center", ncol=2, frameon=False)
fig.tight_layout(rect=(0, 0, 1, 0.9))
fig.savefig(ROOT / "docs/order.png", dpi=200)
