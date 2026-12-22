#pragma once

#include <vector>

#include "Scheduler.h"

// Earliest Eligible Virtual Deadline First.
// Auswahlregel: Unter allen berechtigten Prozessen (Lag >= 0, also
// vruntime <= V) läuft der mit der frühesten virtuellen Deadline.
// Bei gleicher Deadline entscheidet die Reihenfolge der Ankunft.
class EevdfScheduler : public Scheduler {
public:
    void addProcess(Process* process) override;
    void removeProcess(Process* process) override;
    Process* pickNext() override;
    bool tick(Process& process, int deltaMs) override;
    double virtualTime() const override;
    std::string name() const override { return "EEVDF"; }

    // Lag = Gewicht * (V - vruntime); positiv: zu wenig CPU-Zeit erhalten.
    double lag(const Process& process) const;
    bool isEligible(const Process& process) const;

private:
    // Neue Deadline: vruntime + Slice * 1024 / Gewicht
    static void assignDeadline(Process& process);

    // Liste statt Rot-Schwarz-Baum (siehe Vereinfachungen)
    std::vector<Process*> runqueue_;
};
