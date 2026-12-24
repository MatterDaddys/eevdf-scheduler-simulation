#!/usr/bin/env python3
"""Creates charts from the CSV log of the simulator.

Usage:
    ./build/eevdf-sim scenarios/example.csv > output.csv
    python3 scripts/plot.py output.csv

Writes output.png next to the CSV file.
"""

import csv
import sys
from collections import defaultdict
from pathlib import Path

import matplotlib.pyplot as plt


def main() -> int:
    if len(sys.argv) < 2:
        print(f"Usage: {sys.argv[0]} <output.csv>", file=sys.stderr)
        return 1
    csv_path = Path(sys.argv[1])

    # Protokoll einlesen. Pro Tick gibt es eine Zeile pro Prozess, der laufende Prozess
    # steht in jeder dieser Zeilen gleich. Deshalb reicht ein Eintrag pro Tick.
    running = {}                 # Tick -> laufender Prozess ("-" = keiner)
    lag = defaultdict(list)      # Prozess -> Liste von (Tick, Lag)
    with open(csv_path, newline="") as f:
        for row in csv.DictReader(f):
            t = int(row["time_ms"])
            running[t] = row["running"]
            lag[row["process"]].append((t, float(row["lag"])))

    names = sorted(lag)
    ticks = sorted(running)

    # Kumulierte CPU-Zeit: nach jedem Tick bekommt der laufende Prozess 1 ms dazu.
    # Die Steigung der Linie zeigt, welchen Anteil der CPU ein Prozess gerade bekommt.
    cpu_time = {name: [] for name in names}
    total = dict.fromkeys(names, 0)
    for t in ticks:
        if running[t] in total:
            total[running[t]] += 1
        for name in names:
            cpu_time[name].append(total[name])

    fig, (ax_gantt, ax_cpu, ax_lag) = plt.subplots(3, 1, sharex=True, figsize=(10, 8))

    # 1. Gantt-Diagramm: aufeinanderfolgende Ticks desselben Prozesses zu einem Balken zusammenfassen
    for row, name in enumerate(names):
        segments = []
        for t in ticks:
            if running[t] != name:
                continue
            if segments and segments[-1][0] + segments[-1][1] == t:
                segments[-1] = (segments[-1][0], segments[-1][1] + 1)  # Balken verlängern
            else:
                segments.append((t, 1))                                  # neuer Balken
        ax_gantt.broken_barh(segments, (row - 0.4, 0.8), color=f"C{row}")
    ax_gantt.set_yticks(range(len(names)), names)
    ax_gantt.set_title("CPU allocation")

    # 2. Kumulierte CPU-Zeit
    for row, name in enumerate(names):
        ax_cpu.step(ticks, cpu_time[name], where="post", label=name, color=f"C{row}")
    ax_cpu.set_ylabel("CPU time (ms)")
    ax_cpu.set_title("Cumulative CPU time")
    ax_cpu.legend()

    # 3. Lag über die Zeit. Über der Nulllinie ist ein Prozess berechtigt.
    for row, name in enumerate(names):
        times, values = zip(*lag[name])
        ax_lag.plot(times, values, label=name, color=f"C{row}")
    ax_lag.axhline(0, color="grey", linewidth=0.8)
    ax_lag.set_ylabel("Lag")
    ax_lag.set_xlabel("Time (ms)")
    ax_lag.set_title("Lag (eligible above 0)")

    fig.tight_layout()
    png_path = csv_path.with_suffix(".png")
    fig.savefig(png_path, dpi=150)
    print(f"Saved {png_path}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
