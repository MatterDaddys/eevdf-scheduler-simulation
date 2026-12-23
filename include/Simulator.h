#pragma once

#include <ostream>
#include <string>
#include <vector>

#include "Process.h"
#include "EevdfScheduler.h"

// Verwaltet Zeit und Prozesse und fragt den Scheduler, wer läuft.
// Die Simulation läuft in Ticks von 1 ms, ohne echte Prozesse oder Threads.
class Simulator {
public:
    Simulator(std::vector<Process> processes, EevdfScheduler& scheduler);

    // Lässt die Simulation laufen, bis alle Prozesse fertig sind, und
    // schreibt pro Tick eine CSV-Zeile in log.
    void run(std::ostream& log);

    const std::vector<Process>& processes() const { return processes_; }
    int now() const { return nowMs_; }

private:
    void admitArrivals();                   // 1. Ankünfte prüfen
    void logTick(std::ostream& log) const;  // 5. Protokollieren

    // Größe bleibt nach dem Konstruktor fest, der Scheduler hält Zeiger darauf.
    std::vector<Process> processes_;
    EevdfScheduler& scheduler_;
    Process* current_ = nullptr;
    int nowMs_ = 0;
};

// Liest ein Szenario: name,ankunft_ms,rechenzeit_ms,nice,slice_ms
std::vector<Process> loadScenario(const std::string& path);
