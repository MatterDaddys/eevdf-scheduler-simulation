#pragma once

#include <string>

#include "Process.h"

// Abstrakte Basisklasse aller Scheduler.
// Der Scheduler entscheidet nur, welcher Prozess als Nächstes läuft, und
// führt seine eigene Buchhaltung (vruntime, Deadline, ...). Zeit und
// Prozessverwaltung liegen beim Simulator.
class Scheduler {
public:
    virtual ~Scheduler() = default;

    // Ein Prozess ist angekommen und wird ab jetzt berücksichtigt.
    virtual void addProcess(Process* process) = 0;

    // Ein Prozess ist fertig und wird nicht mehr berücksichtigt.
    virtual void removeProcess(Process* process) = 0;

    // Wählt den nächsten Prozess, nullptr wenn keiner bereit ist.
    virtual Process* pickNext() = 0;

    // Der Prozess ist deltaMs gelaufen. Rückgabe true, wenn er die CPU
    // abgeben muss (z. B. weil sein Slice verbraucht ist).
    virtual bool tick(Process& process, int deltaMs) = 0;

    // Virtuelle Zeit V für das Protokoll; Scheduler ohne V liefern 0.
    virtual double virtualTime() const { return 0.0; }

    virtual std::string name() const = 0;
};
