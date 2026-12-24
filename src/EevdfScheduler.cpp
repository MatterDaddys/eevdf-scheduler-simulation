#include "EevdfScheduler.h"

#include <algorithm>

void EevdfScheduler::addProcess(Process* process) {
    // New processes start with vruntime = V. That means lag = 0.
    process->vruntime = virtualTime();
    process->usedInSliceMs = 0;
    assignDeadline(*process);
    runqueue_.push_back(process);
}

void EevdfScheduler::removeProcess(Process* process) {
    // std::remove cuts the desired process loose and shifts everything else back. std::erase then cuts the end.
    runqueue_.erase(std::remove(runqueue_.begin(), runqueue_.end(), process), runqueue_.end());
}

// Iterates through every process and looks for eligible ones with the shortest deadline.
Process* EevdfScheduler::pickNext() {
    Process* best = nullptr;
    for (Process* p : runqueue_) {
        if (!isEligible(*p)) {
            continue;
        }
        if (best == nullptr || p->deadline < best->deadline) {
            best = p;
        }
    }
    return best;
}

// Performs a tick in the scheduling.
bool EevdfScheduler::tick(Process& process) {
    process.remainingMs -= 1;
    process.usedInSliceMs += 1;
    process.vruntime += 1024.0 / process.weight;

    if (process.isFinished()) {
        return true;
    }
    if (process.usedInSliceMs >= kSliceMs) {
        // Slice is now completed and the next process has to be evaluated.
        process.usedInSliceMs = 0;
        assignDeadline(process);
        return true;
    }
    return false;
}

// Calculates the virtualTime V using: sum(weight * vruntime) / sum(weight).
double EevdfScheduler::virtualTime() const {
    if (runqueue_.empty()) {
        return 0.0;  // Fallback to prevent division by 0
    }
    double weightedSum = 0.0;
    double weightSum = 0.0;
    for (const Process* p : runqueue_) {
        weightedSum += p->weight * p->vruntime;
        weightSum += p->weight;
    }
    return weightedSum / weightSum;
}

// Calculates the lag using: weight * (V - vruntime).
double EevdfScheduler::lag(const Process& process) const {
    return process.weight * (virtualTime() - process.vruntime);
}

// Checks whether the lag is >= 0 or not.
bool EevdfScheduler::isEligible(const Process& process) const {
    // Rounds lag value up using -1e-9 to ensure that the algorithm doesn't get stuck at −0,0000000000095.
    return lag(process) >= -1e-9;
}

// Calculate and assign deadline using: vruntime + slice * 1024 / weight
void EevdfScheduler::assignDeadline(Process& process) {
    process.deadline = process.vruntime + kSliceMs * 1024.0 / process.weight;
}
