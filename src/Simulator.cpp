#include "Simulator.h"

#include <algorithm>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <utility>

Simulator::Simulator(std::vector<Process> processes) : processes_(std::move(processes)) {}

void Simulator::run(std::ostream& log) {
    log << "time_ms,running,V,process,vruntime,lag,deadline\n";

    // Lambda function that uses std::any_of to check if any processes aren't finished yet.
    auto anyUnfinished = [this] {
        return std::any_of(processes_.begin(), processes_.end(),
                           [](const Process& p) { return !p.isFinished(); });
    };

    // Processes with new ticks until all processes are finished.
    while (anyUnfinished()) {
        // Check for new process to reach arrival_Ms.
        admitArrivals();

        // Checks whether tick() reached the end of the slice and a new process has to be picked.
        if (current_ == nullptr) {
            current_ = scheduler_.pickNext();
        }

        // Logs every processes state for each tick.
        logTick(log);

        // Checks the current state.
        if (current_ != nullptr && scheduler_.tick(*current_)) {
            if (current_->isFinished()) {
                current_->finishMs = nowMs_ + 1;
                scheduler_.removeProcess(current_);
            }
            current_ = nullptr;  // CPU is now free
        }

        nowMs_ += 1;
    }
}

// Loops through every process and looks if it has arrived and didn't finish yet.
void Simulator::admitArrivals() {
    for (Process& p : processes_) {
        if (p.arrivalMs == nowMs_ && !p.isFinished()) {
            scheduler_.addProcess(&p);
        }
    }
}

void Simulator::logTick(std::ostream& log) const {
    const double v = scheduler_.virtualTime();
    const std::string running = current_ != nullptr ? current_->name : "-";

    // Prints information for every process into the log stream.
    for (const Process& p : processes_) {
        if (p.arrivalMs > nowMs_ || p.isFinished()) {
            continue;
        }
        log << nowMs_ << ',' << running << ',' << v << ',' << p.name << ','
            << p.vruntime << ',' << scheduler_.lag(p) << ',' << p.deadline << '\n';
    }
}

// Does the CSV parsing
std::vector<Process> loadScenario(const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("File not found: " + path);
    }

    std::vector<Process> processes;
    std::string line;
    std::getline(file, line);  // Skip headline

    // Format: name,arrival_ms,burst_ms,nice
    while (std::getline(file, line)) {
        if (line.empty()) {
            continue;
        }
        std::stringstream fields(line);
        std::string name, arrival, burst, nice;
        std::getline(fields, name, ',');
        std::getline(fields, arrival, ',');
        std::getline(fields, burst, ',');
        std::getline(fields, nice, ',');
        processes.emplace_back(name, std::stoi(arrival), std::stoi(burst), std::stoi(nice));
    }
    return processes;
}
