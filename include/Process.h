#pragma once

#include <string>

// Data comes from static CSV-File and get's changed dynamically by the scheduler.
struct Process {
    // --- From the CSV-File ---
    std::string name;
    int arrivalMs = 0;   // At which Ms the process should arrive
    int burstMs = 0;     // Total cpu time needed
    int nice = 0;        // -20 (high) to 19 (low)

    // The weight get's calculated by the nice-value. E.g. Nice 0 = 1024, Nice 5  = 335, Nice -5 = 3121.
    int weight = 1024;   // Calculated by weightFromNice()

    // --- Dynamic values at runtime ---
    int remainingMs = 0;     // Remaining cpu time
    int usedInSliceMs = 0;   // Already used cpu time in current slice
    double vruntime = 0.0;   // vruntime += 1ms * 1024 / weight
    double deadline = 0.0;   // deadline = vruntime + slice * 1024 / weight
    int finishMs = -1;       // Time, when the process has been finished

    // --- Other important values ---
    // int v = sum(weight * vruntime) / sum(weight)
    // int lag = weight * (V - vruntime)

    Process(std::string name, int arrivalMs, int burstMs, int nice);

    bool isFinished() const { return remainingMs <= 0; }
};

// Gets the process weight using the nice value from the CSV-File.
// (Nice 0 = 1024, Nice 5 = 335). Values outside these ranges are applied to the edges.
int weightFromNice(int nice);
