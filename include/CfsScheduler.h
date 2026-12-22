#pragma once

#include <vector>

#include "Scheduler.h"

// Completely Fair Scheduler (optional, für den Vergleich).
// Auswahlregel: Der Prozess mit der kleinsten vruntime läuft.
class CfsScheduler : public Scheduler {
public:
    void addProcess(Process* process) override;
    void removeProcess(Process* process) override;
    Process* pickNext() override;
    bool tick(Process& process, int deltaMs) override;
    std::string name() const override { return "CFS"; }

private:
    std::vector<Process*> runqueue_;
};
