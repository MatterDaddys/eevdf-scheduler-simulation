#pragma once

#include <string>

// Daten eines simulierten Prozesses.
// Statische Werte kommen aus dem Szenario (CSV), dynamische Werte
// werden vom Simulator bzw. Scheduler während der Simulation gepflegt.
struct Process {
    // --- aus dem Szenario ---
    std::string name;
    int arrivalMs = 0;   // ankunft_ms
    int burstMs = 0;     // rechenzeit_ms (gesamte benötigte CPU-Zeit)
    int nice = 0;        // -20 (hoch) bis 19 (niedrig)
    int sliceMs = 0;     // slice_ms

    // --- abgeleitet ---
    int weight = 1024;   // aus dem Nice-Wert, siehe weightFromNice()

    // --- Laufzeitzustand ---
    int remainingMs = 0;     // noch benötigte CPU-Zeit
    int usedInSliceMs = 0;   // im aktuellen Slice bereits verbraucht
    double vruntime = 0.0;   // nach Gewicht skalierte Laufzeit
    double deadline = 0.0;   // virtuelle Deadline (EEVDF)
    int finishMs = -1;       // Zeitpunkt der Fertigstellung, -1 = läuft noch

    Process() = default;
    Process(std::string name, int arrivalMs, int burstMs, int nice, int sliceMs);

    bool isFinished() const { return remainingMs <= 0; }
};

// Gewicht zum Nice-Wert wie in der Kernel-Tabelle sched_prio_to_weight
// (Nice 0 = 1024, Nice 5 = 335). Werte außerhalb von -20..19 werden begrenzt.
int weightFromNice(int nice);
