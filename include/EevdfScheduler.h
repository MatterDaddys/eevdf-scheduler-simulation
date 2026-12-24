#pragma once

#include <vector>

#include "Process.h"

// Earliest Eligible Virtual Deadline First.
// Right here lives the actual Schedulers logic.
// It receives tasks from Simulator.cpp and processes them using Eevdf calculations.
class EevdfScheduler {
public:
    // The slice length tells the Scheduler the minimum amount of ticks, that a processes need to be held.
    // Static slice length for all processes (like in Kernel 6.6).
    static constexpr int kSliceMs = 3;

    // Adds an arrived process to the schedulers list.
    void addProcess(Process* process);

    // Removes a process from the list after completion.
    void removeProcess(Process* process);

    // Chooses the next process. Returns nullptr when no one's available.
    Process* pickNext();

    // Represents 1ms runtime. 1 millisecond == 1 tick.
    // Returns true if the end of a process or slice is reached.
    bool tick(Process& process);

    // Virtual time represents the average runtime across all processes.
    double virtualTime() const; // sum(weight * vruntime) / sum(weight)

    // Lag represents whether the processes got too much or too little cpu time yet.
    // If Lag > 0, it means the process didn't receive enough cpu time.
    double lag(const Process& process) const; // weight * (V - vruntime)

    // Decides whether if the process is a candidate for the next process selection.
    bool isEligible(const Process& process) const; // Lag >= 0

private:
    // Assigns a new deadline to the process.
    static void assignDeadline(Process& process);

    // List of all arrived & uncompleted processes.
    // In production the Kernel uses a fully balanced binary tree for the selection.
    // But we will be iterating through every item in this simulation manually.
    std::vector<Process*> runqueue_;
};
