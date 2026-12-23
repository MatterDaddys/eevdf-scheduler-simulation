#pragma once

#include <vector>

#include "Process.h"

// Earliest Eligible Virtual Deadline First.
// Entscheidet nur, welcher Prozess als Nächstes läuft, und führt die
// Buchhaltung (vruntime, V, Lag, Deadline). Zeit und Prozessverwaltung
// liegen beim Simulator.
//
// Auswahlregel: Unter allen berechtigten Prozessen (Lag >= 0, also
// vruntime <= V) läuft der mit der frühesten virtuellen Deadline.
// Bei gleicher Deadline entscheidet die Reihenfolge der Ankunft.
class EevdfScheduler {
public:
    // Ein Prozess ist angekommen und wird ab jetzt berücksichtigt.
    void addProcess(Process* process);

    // Ein Prozess ist fertig und wird nicht mehr berücksichtigt.
    void removeProcess(Process* process);

    // Wählt den nächsten Prozess, nullptr wenn keiner bereit ist.
    Process* pickNext();

    // Der Prozess ist deltaMs gelaufen. Rückgabe true, wenn er die CPU
    // abgeben muss, weil sein Slice verbraucht ist.
    bool tick(Process& process, int deltaMs);

    // Virtuelle Zeit V: gewichteter Durchschnitt aller vruntimes.
    double virtualTime() const;

    // Lag = Gewicht * (V - vruntime); positiv: zu wenig CPU-Zeit erhalten.
    double lag(const Process& process) const;
    bool isEligible(const Process& process) const;

private:
    // Neue Deadline: vruntime + Slice * 1024 / Gewicht
    static void assignDeadline(Process& process);

    // Liste statt Rot-Schwarz-Baum (siehe Vereinfachungen)
    std::vector<Process*> runqueue_;
};
