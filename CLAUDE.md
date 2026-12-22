# EEVDF Scheduler Simulation

Simulation des Linux-Schedulers **Earliest Eligible Virtual Deadline First (EEVDF)** in C++. EEVDF löst ab Kernelversion 6.6 den Completely Fair Scheduler (CFS) ab.

Das Projekt ist eine Studienarbeit. Es bildet die Auswahllogik von EEVDF nach, zeigt sie an mehreren simulierten Prozessen mit unterschiedlichen Prioritäten und vergleicht EEVDF mit CFS, EDF und Multilevel Feedback Queue (MLFQ).

> **Status:** in Entwicklung. Diese README beschreibt den geplanten Stand.

## Grundbegriffe

| Begriff | Bedeutung |
|---|---|
| Nice-Wert | Priorität von -20 (hoch) bis 19 (niedrig) |
| Gewicht | Aus dem Nice-Wert abgeleitet, z. B. Nice 0 = 1024, Nice 5 = 335 |
| vruntime | Nach Gewicht skalierte Laufzeit eines Prozesses |
| V | Virtuelle Zeit: gewichteter Durchschnitt aller vruntimes |
| Lag | Gewicht × (V - vruntime); positiv heißt, der Prozess hat zu wenig CPU-Zeit erhalten |
| Slice | Zeitscheibe, die ein Prozess pro Anforderung erhält |
| Virtuelle Deadline | vruntime + Slice × 1024 / Gewicht (bei Vergabe des Slices) |

**Auswahlregel:** Unter allen berechtigten Prozessen (Lag ≥ 0, also vruntime ≤ V) läuft der mit der frühesten virtuellen Deadline.

## Projektstruktur

```
eevdf-scheduler-simulation/
├── CMakeLists.txt
├── README.md
├── include/
│   ├── Process.h          # Daten eines Prozesses
│   ├── Scheduler.h        # abstrakte Basisklasse
│   ├── EevdfScheduler.h
│   ├── CfsScheduler.h     # optional, für den Vergleich
│   └── Simulator.h
├── src/                   # Implementierungen und main.cpp
├── scenarios/             # Prozesse als CSV
├── tests/
├── scripts/plot.py        # optional: Diagramme aus der CSV-Ausgabe
└── docs/                  # Dokumentation und Präsentation
```

Der Simulator verwaltet Zeit und Prozesse. Der Scheduler entscheidet nur, welcher Prozess als Nächstes läuft. Dadurch lassen sich weitere Scheduler ergänzen, ohne den Simulator zu ändern.

## Bauen und Ausführen

Voraussetzungen: C++17-Compiler und CMake.

```bash
cmake -S . -B build
cmake --build build
./build/eevdf-sim scenarios/beispiel.csv
```

## Szenarien

Ein Szenario ist eine CSV-Datei mit einer Zeile pro Prozess:

```csv
name,ankunft_ms,rechenzeit_ms,nice,slice_ms
A,0,40,0,4
B,0,40,5,4
C,10,20,0,2
```

Geplante Demos:

- **Gleiche Priorität:** Alle Prozesse erhalten gleich viel CPU-Zeit.
- **Verschiedene Nice-Werte:** Die CPU-Zeit verteilt sich nach Gewicht. Bei zwei Prozessen mit Nice 0 und Nice 5 sind es etwa 75 % zu 25 %.
- **Kurze und lange Slices:** Prozesse mit kurzem Slice kommen früher dran, erhalten insgesamt aber nicht mehr CPU-Zeit.
- **Spätere Ankunft:** Neue Prozesse kommen während der laufenden Simulation hinzu.

## Ablauf der Simulation

Die Simulation läuft in Ticks von 1 ms. Es werden keine echten Prozesse oder Threads gestartet, die Ergebnisse sind daher reproduzierbar.

1. **Ankünfte prüfen:** Neue Prozesse starten mit vruntime = V (Lag 0) und erhalten eine Deadline.
2. **Prozess wählen:** Ist die CPU frei, gilt die Auswahlregel oben.
3. **Ausführen:** Der Prozess läuft 1 ms, seine vruntime steigt um 1 ms × 1024 / Gewicht.
4. **Zustand prüfen:** Fertige Prozesse werden entfernt. Bei verbrauchtem Slice gibt es eine neue Deadline und die CPU wird frei.
5. **Protokollieren:** Zeit, laufender Prozess, V, vruntime, Lag und Deadline werden ausgegeben.

## Rechenbeispiel

A, B und C haben Nice 0. A und B haben 4 ms Slice, C hat 2 ms. Bei gleicher Deadline entscheidet die Reihenfolge A, B, C.

| Zeit (ms) | vruntime A / B / C | V | Deadline A / B / C | Berechtigt | Läuft |
|---|---|---|---|---|---|
| 0 | 0 / 0 / 0 | 0 | 4 / 4 / 2 | A, B, C | C (2 ms) |
| 2 | 0 / 0 / 2 | 0,67 | 4 / 4 / 4 | A, B | A (4 ms) |
| 6 | 4 / 0 / 2 | 2 | 8 / 4 / 4 | B, C | B (4 ms) |
| 10 | 4 / 4 / 2 | 3,33 | 8 / 8 / 4 | C | C (2 ms) |
| 12 | 4 / 4 / 4 | 4 | 8 / 8 / 6 | A, B, C | C, Zyklus beginnt neu |

Nach 12 ms hat jeder Prozess 4 ms CPU-Zeit erhalten. C kam wegen des kürzeren Slices früher und öfter dran. Das Beispiel dient auch als Unittest.

## Vergleich mit anderen Schedulern

| Scheduler | Auswahl | Vorteile | Nachteile | Einsatzbereich |
|---|---|---|---|---|
| **EEVDF** | Früheste virtuelle Deadline unter den berechtigten Prozessen | Fair, Latenz über den Slice steuerbar, weniger Heuristiken als CFS | Komplexer, keine harten Echtzeitgarantien | Linux ab 6.6: Desktop, Server |
| **CFS** | Kleinste vruntime | Fair, lange bewährt | Latenz nur indirekt über Heuristiken steuerbar | Linux 2.6.23 bis 6.5 |
| **EDF** | Früheste reale Deadline | Auf einer CPU optimal, solange das System nicht überlastet ist | Deadlines müssen bekannt sein, unvorhersehbar bei Überlast | Echtzeitsysteme |
| **MLFQ** | Höchste Prioritätswarteschlange, Einstufung nach Verhalten | Gute Antwortzeiten ohne Vorwissen über Prozesse | Viele Parameter, Verhungern ohne regelmäßiges Anheben der Priorität | Allgemeine interaktive Systeme |

## Vereinfachungen gegenüber dem Kernel

- Es wird nur eine CPU simuliert, ohne Lastverteilung.
- Die Prozesse liegen in einer Liste statt in einem Rot-Schwarz-Baum.
- Blockieren durch I/O ist zunächst nicht enthalten.
- Ein laufender Prozess wird erst nach Ablauf seines Slices verdrängt.
- Kosten für Kontextwechsel werden nicht berücksichtigt.
- Der Slice ist pro Prozess einstellbar. In Kernel 6.6 haben normale Prozesse denselben Basis-Slice, einstellbar wurde er erst mit 6.12.

## Nächste Schritte

- [ ] `Process` und `EevdfScheduler` implementieren
- [ ] Rechenbeispiel als Unittest umsetzen
- [ ] Simulator und CSV-Szenarien
- [ ] Prioritäten und spätere Ankünfte demonstrieren
- [ ] Diagramme erstellen
- [ ] Optional: CFS für den direkten Vergleich
- [ ] Dokumentation und Präsentation

## Quellen

- I. Stoica, H. Abdel-Wahab: *Earliest Eligible Virtual Deadline First: A Flexible and Accurate Mechanism for Proportional Share Resource Allocation*, 1995
- Linux-Kernel-Dokumentation: [EEVDF Scheduler](https://docs.kernel.org/scheduler/sched-eevdf.html)
- Linux-Kernel-Dokumentation: [CFS Scheduler](https://docs.kernel.org/scheduler/sched-design-CFS.html)