# EEVDF Scheduler Simulation

Simulation of the Linux scheduler **Earliest Eligible Virtual Deadline First (EEVDF)** in C++. Starting with kernel version 6.6, EEVDF replaces the Completely Fair Scheduler (CFS).

The project reproduces the selection logic of EEVDF and demonstrates it with several simulated processes of different priorities.

## Quick start

Requirements: a C++17 compiler and CMake 3.16 or newer.

```bash
cmake -S . -B build
cmake --build build
./build/eevdf-sim scenarios/example.csv
```

The simulator writes its log as CSV to the console. To save it to a file:

```bash
./build/eevdf-sim scenarios/example.csv > output.csv
```

Run the test:

```bash
ctest --test-dir build
```

Create charts from a saved log. The first time, set up a virtual environment with the required packages:

```bash
python3 -m venv .venv
.venv/bin/pip install -r requirements.txt
```

Then:

```bash
.venv/bin/python scripts/plot.py output.csv
```

This writes `output.png` with the CPU allocation, the cumulative CPU time and the lag of every process.

## Basic terms

| Term | Meaning |
|---|---|
| Nice value | Priority from -20 (high) to 19 (low) |
| Weight | Derived from the nice value, e.g. nice 0 = 1024, nice 5 = 335 |
| vruntime | Runtime of a process, scaled by its weight |
| V | Virtual time: weighted average of all vruntimes |
| Lag | Weight × (V - vruntime); positive means the process has received too little CPU time |
| Slice | Time a process runs before the scheduler picks again; fixed at 3 ms for all processes |
| Virtual deadline | vruntime + slice × 1024 / weight (when the slice is assigned) |

**Selection rule:** Among all eligible processes (lag ≥ 0, i.e. vruntime ≤ V), the one with the earliest virtual deadline runs. If deadlines are equal, the process that arrived first wins.

## Input: scenarios

A scenario is a CSV file with a header line and one line per process:

```csv
name,arrival_ms,burst_ms,nice
A,0,40,0
B,0,40,5
C,10,20,0
```

| Column | Meaning |
|---|---|
| `name` | Name of the process |
| `arrival_ms` | Time at which the process arrives |
| `burst_ms` | Total CPU time the process needs |
| `nice` | Priority from -20 (high) to 19 (low) |

## Output: simulation log

For every tick, the simulator writes one line per process that has arrived and is not finished yet:

```csv
time_ms,running,V,process,vruntime,lag,deadline
0,A,0,A,0,0,3
0,A,0,B,0,0,9.17015
1,A,0.753495,A,1,-252.421,3
1,A,0.753495,B,0,252.421,9.17015
```

| Column | Meaning |
|---|---|
| `time_ms` | Current tick |
| `running` | Process that runs in this tick (`-` if none) |
| `V` | Virtual time |
| `process` | Process this line describes |
| `vruntime`, `lag`, `deadline` | State of that process |

Only one process runs per tick. The other lines show the state of the waiting processes, which explains why the scheduler picked the running one.

## How the simulation works

The simulation runs in ticks of 1 ms. No real processes or threads are started, so the results are reproducible.

1. **Check arrivals:** New processes start with vruntime = V (lag 0) and receive a deadline.
2. **Pick a process:** If the CPU is free, the selection rule above applies.
3. **Log:** The state is written out before execution, so each line shows the state on which the decision was based.
4. **Execute:** The process runs for 1 ms, its vruntime increases by 1 ms × 1024 / weight.
5. **Check state:** Finished processes are removed. When the slice is used up, the process receives a new deadline and the CPU becomes free.

The `Simulator` manages time and processes. The `EevdfScheduler` only decides which process runs next.

## Worked example

A, B and C have nice 0. A and B start at 0 ms, C arrives at 3 ms.

| Time (ms) | vruntime A / B / C | V | Deadline A / B / C | Eligible | Runs |
|---|---|---|---|---|---|
| 0 | 0 / 0 / – | 0 | 3 / 3 / – | A, B | A |
| 3 | 3 / 0 / 1.5 | 1.5 | 6 / 3 / 4.5 | B, C | B |
| 6 | 3 / 3 / 1.5 | 2.5 | 6 / 6 / 4.5 | C | C |
| 9 | 3 / 3 / 4.5 | 3.5 | 6 / 6 / 7.5 | A, B | A |
| 12 | 6 / 3 / 4.5 | 4.5 | 9 / 6 / 7.5 | B, C | B |
| 15 | 6 / 6 / 4.5 | 5.5 | 9 / 9 / 7.5 | C | C |

C joins with lag 0 (vruntime = V) and gets its fair share right away. `tests/test_eevdf.cpp` checks this table.

## Comparison with other schedulers

| Scheduler | Selection | Advantages | Disadvantages | Field of use |
|---|---|---|---|---|
| **EEVDF** | Earliest virtual deadline among eligible processes | Fair, latency controllable via the slice, fewer heuristics than CFS | More complex, no hard real-time guarantees | Linux from 6.6: desktop, server |
| **CFS** | Smallest vruntime | Fair, proven over many years | Latency only indirectly controllable via heuristics | Linux 2.6.23 to 6.5 |
| **EDF** | Earliest real deadline | Optimal on a single CPU as long as the system is not overloaded | Deadlines must be known, unpredictable under overload | Real-time systems |
| **MLFQ** | Highest-priority queue, classification by behaviour | Good response times without prior knowledge of processes | Many parameters, starvation without regular priority boosts | General interactive systems |

Only EEVDF is implemented in this project. The other schedulers are listed for comparison.

## Simplifications compared to the kernel

- Only one CPU is simulated, without load balancing.
- Processes are kept in a list instead of a red-black tree.
- Blocking on I/O is not included.
- A running process is only preempted once its slice has expired or it has finished.
- Context switch costs are not taken into account.
- All processes share the same fixed slice of 3 ms. In kernel 6.6 the base slice depends on the number of CPUs; from 6.12 on, a process can request its own slice.
- Values are calculated with floating point numbers in milliseconds instead of integers in nanoseconds.

## Sources

- I. Stoica, H. Abdel-Wahab: *Earliest Eligible Virtual Deadline First: A Flexible and Accurate Mechanism for Proportional Share Resource Allocation*, 1995
- Linux kernel documentation: [EEVDF Scheduler](https://docs.kernel.org/scheduler/sched-eevdf.html)
- Linux kernel documentation: [CFS Scheduler](https://docs.kernel.org/scheduler/sched-design-CFS.html)
