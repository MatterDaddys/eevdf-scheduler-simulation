#pragma once

#include <ostream>
#include <string>
#include <vector>

#include "Process.h"
#include "EevdfScheduler.h"

// Manages processes and time for the simulation.
class Simulator {
public:
    // The constructor takes the parsed process list from loadScenario() as parameters.
    Simulator(std::vector<Process> processes);

    // Start the simulation until no more processes are left.
    void run(std::ostream& log);

    // --- Optional Getters ---
    const std::vector<Process>& processes() const { return processes_; }
    int now() const { return nowMs_; }

private:
    // Check whether new processes have reached arrival_ms and should be added to the scheduler.
    void admitArrivals();
    // Logs the current state for every process for the current tick.
    void logTick(std::ostream& log) const;

    std::vector<Process> processes_;
    EevdfScheduler scheduler_;
    Process* current_ = nullptr;
    int nowMs_ = 0;
};

// Parses in a scenario as a CSV-File.
std::vector<Process> loadScenario(const std::string& path);
