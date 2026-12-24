# EEVDF Scheduler Simulation

Simulation of the Linux scheduler **Earliest Eligible Virtual Deadline First (EEVDF)** in C++. Starting with kernel version 6.6, EEVDF replaces the Completely Fair Scheduler (CFS).

This project is a student research paper. It reproduces the selection logic of EEVDF, demonstrates it with several simulated processes of different priorities and compares EEVDF with CFS, EDF and Multilevel Feedback Queue (MLFQ).

> **Status:** in development. This README describes the planned state.

## Basic terms

| Term | Meaning |
|---|---|
| Nice value | Priority from -20 (high) to 19 (low) |
| Weight | Derived from the nice value, e.g. nice 0 = 1024, nice 5 = 335 |
| vruntime | Runtime of a process, scaled by its weight |
| V | Virtual time: weighted average of all vruntimes |
| Lag | Weight × (V - vruntime); positive means the process has received too little CPU time |
| Slice | Time slice a process receives per request; fixed at 3 ms for all processes |
| Virtual deadline | vruntime + slice × 1024 / weight (when the slice is assigned) |

**Selection rule:** Among all eligible processes (lag ≥ 0, i.e. vruntime ≤ V), the one with the earliest virtual deadline runs.

## Project structure

```
eevdf-scheduler-simulation/
├── CMakeLists.txt
├── README.md
├── include/
│   ├── Process.h          # Data of a process
│   ├── EevdfScheduler.h
│   └── Simulator.h
├── src/                   # Implementations and main.cpp
├── scenarios/             # Processes as CSV
├── tests/
├── scripts/plot.py        # optional: charts from the CSV output
└── docs/                  # Documentation and presentation
```

The simulator manages time and processes. The scheduler only decides which process runs next.

## Build and run

Requirements: C++17 compiler and CMake.

```bash
cmake -S . -B build
cmake --build build
./build/eevdf-sim scenarios/example.csv
```

## Scenarios

A scenario is a CSV file with one line per process:

```csv
name,arrival_ms,burst_ms,nice
A,0,40,0
B,0,40,5
C,10,20,0
```

Planned demos:

- **Equal priority:** All processes receive the same amount of CPU time.
- **Different nice values:** CPU time is distributed according to weight. With two processes at nice 0 and nice 5, the split is about 75 % to 25 %.
- **Later arrival:** New processes join while the simulation is running.

## Simulation flow

The simulation runs in ticks of 1 ms. No real processes or threads are started, so the results are reproducible.

1. **Check arrivals:** New processes start with vruntime = V (lag 0) and receive a deadline.
2. **Pick a process:** If the CPU is free, the selection rule above applies.
3. **Log:** Time, running process, V, vruntime, lag and deadline are written out before execution. Each line therefore shows the state on which the decision was based.
4. **Execute:** The process runs for 1 ms, its vruntime increases by 1 ms × 1024 / weight.
5. **Check state:** Finished processes are removed. When the slice is used up, the process receives a new deadline and the CPU becomes free.

## Worked example

A, B and C have nice 0, the slice is 3 ms. A and B start at 0 ms, C arrives at 3 ms. If deadlines are equal, the order A, B, C decides.

| Time (ms) | vruntime A / B / C | V | Deadline A / B / C | Eligible | Runs |
|---|---|---|---|---|---|
| 0 | 0 / 0 / – | 0 | 3 / 3 / – | A, B | A |
| 3 | 3 / 0 / 1.5 | 1.5 | 6 / 3 / 4.5 | B, C | B |
| 6 | 3 / 3 / 1.5 | 2.5 | 6 / 6 / 4.5 | C | C |
| 9 | 3 / 3 / 4.5 | 3.5 | 6 / 6 / 7.5 | A, B | A |
| 12 | 6 / 3 / 4.5 | 4.5 | 9 / 6 / 7.5 | B, C | B |
| 15 | 6 / 6 / 4.5 | 5.5 | 9 / 9 / 7.5 | C | C |

C starts at 3 ms with vruntime = V = 1.5, i.e. with lag 0, and is immediately eligible. C is neither favoured nor disadvantaged: from 3 ms to 18 ms, all three processes receive 5 ms of CPU time each. The example also serves as the unit test.

## Comparison with other schedulers

| Scheduler | Selection | Advantages | Disadvantages | Field of use |
|---|---|---|---|---|
| **EEVDF** | Earliest virtual deadline among eligible processes | Fair, latency controllable via the slice, fewer heuristics than CFS | More complex, no hard real-time guarantees | Linux from 6.6: desktop, server |
| **CFS** | Smallest vruntime | Fair, proven over many years | Latency only indirectly controllable via heuristics | Linux 2.6.23 to 6.5 |
| **EDF** | Earliest real deadline | Optimal on a single CPU as long as the system is not overloaded | Deadlines must be known, unpredictable under overload | Real-time systems |
| **MLFQ** | Highest-priority queue, classification by behaviour | Good response times without prior knowledge of processes | Many parameters, starvation without regular priority boosts | General interactive systems |

## Simplifications compared to the kernel

- Only one CPU is simulated, without load balancing.
- Processes are kept in a list instead of a red-black tree.
- Blocking on I/O is not included for now.
- A running process is only preempted once its slice has expired.
- Context switch costs are not taken into account.
- All processes share the same fixed slice of 3 ms. In kernel 6.6 the base slice depends on the number of CPUs; from 6.12 on, a process can request its own slice.

## Next steps

- [ ] Implement `Process` and `EevdfScheduler`
- [ ] Implement the worked example as a unit test
- [ ] Simulator and CSV scenarios
- [ ] Demonstrate priorities and later arrivals
- [ ] Create charts
- [ ] Documentation and presentation

## Sources

- I. Stoica, H. Abdel-Wahab: *Earliest Eligible Virtual Deadline First: A Flexible and Accurate Mechanism for Proportional Share Resource Allocation*, 1995
- Linux kernel documentation: [EEVDF Scheduler](https://docs.kernel.org/scheduler/sched-eevdf.html)
- Linux kernel documentation: [CFS Scheduler](https://docs.kernel.org/scheduler/sched-design-CFS.html)
