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
| Slice | Zeitscheibe, die ein Prozess pro Anforderung erhält; fest 3 ms für alle Prozesse |
| Virtuelle Deadline | vruntime + Slice × 1024 / Gewicht (bei Vergabe des Slices) |

**Auswahlregel:** Unter allen berechtigten Prozessen (Lag ≥ 0, also vruntime ≤ V) läuft der mit der frühesten virtuellen Deadline.

## Projektstruktur

```
eevdf-scheduler-simulation/
├── CMakeLists.txt
├── README.md
├── include/
│   ├── Process.h          # Daten eines Prozesses
│   ├── EevdfScheduler.h
│   └── Simulator.h
├── src/                   # Implementierungen und main.cpp
├── scenarios/             # Prozesse als CSV
├── tests/
├── scripts/plot.py        # optional: Diagramme aus der CSV-Ausgabe
└── docs/                  # Dokumentation und Präsentation
```

Der Simulator verwaltet Zeit und Prozesse. Der Scheduler entscheidet nur, welcher Prozess als Nächstes läuft.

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
name,ankunft_ms,rechenzeit_ms,nice
A,0,40,0
B,0,40,5
C,10,20,0
```

Geplante Demos:

- **Gleiche Priorität:** Alle Prozesse erhalten gleich viel CPU-Zeit.
- **Verschiedene Nice-Werte:** Die CPU-Zeit verteilt sich nach Gewicht. Bei zwei Prozessen mit Nice 0 und Nice 5 sind es etwa 75 % zu 25 %.
- **Spätere Ankunft:** Neue Prozesse kommen während der laufenden Simulation hinzu.

## Ablauf der Simulation

Die Simulation läuft in Ticks von 1 ms. Es werden keine echten Prozesse oder Threads gestartet, die Ergebnisse sind daher reproduzierbar.

1. **Ankünfte prüfen:** Neue Prozesse starten mit vruntime = V (Lag 0) und erhalten eine Deadline.
2. **Prozess wählen:** Ist die CPU frei, gilt die Auswahlregel oben.
3. **Ausführen:** Der Prozess läuft 1 ms, seine vruntime steigt um 1 ms × 1024 / Gewicht.
4. **Zustand prüfen:** Fertige Prozesse werden entfernt. Bei verbrauchtem Slice gibt es eine neue Deadline und die CPU wird frei.
5. **Protokollieren:** Zeit, laufender Prozess, V, vruntime, Lag und Deadline werden ausgegeben.

## Rechenbeispiel

A, B und C haben Nice 0, der Slice beträgt 3 ms. A und B starten bei 0 ms, C kommt bei 3 ms an. Bei gleicher Deadline entscheidet die Reihenfolge A, B, C.

| Zeit (ms) | vruntime A / B / C | V | Deadline A / B / C | Berechtigt | Läuft |
|---|---|---|---|---|---|
| 0 | 0 / 0 / – | 0 | 3 / 3 / – | A, B | A |
| 3 | 3 / 0 / 1,5 | 1,5 | 6 / 3 / 4,5 | B, C | B |
| 6 | 3 / 3 / 1,5 | 2,5 | 6 / 6 / 4,5 | C | C |
| 9 | 3 / 3 / 4,5 | 3,5 | 6 / 6 / 7,5 | A, B | A |
| 12 | 6 / 3 / 4,5 | 4,5 | 9 / 6 / 7,5 | B, C | B |
| 15 | 6 / 6 / 4,5 | 5,5 | 9 / 9 / 7,5 | C | C |

C startet bei 3 ms mit vruntime = V = 1,5, also mit Lag 0, und wird sofort berechtigt. C wird weder bevorzugt noch benachteiligt: Von 3 ms bis 18 ms erhalten alle drei Prozesse je 5 ms CPU-Zeit. Das Beispiel dient auch als Unittest.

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
- Alle Prozesse haben denselben festen Slice von 3 ms. Im Kernel 6.6 hängt der Basis-Slice von der Anzahl der CPUs ab, ab 6.12 kann ein Prozess einen eigenen Slice anfordern.

## Nächste Schritte

- [ ] `Process` und `EevdfScheduler` implementieren
- [ ] Rechenbeispiel als Unittest umsetzen
- [ ] Simulator und CSV-Szenarien
- [ ] Prioritäten und spätere Ankünfte demonstrieren
- [ ] Diagramme erstellen
- [ ] Dokumentation und Präsentation

## Quellen

- I. Stoica, H. Abdel-Wahab: *Earliest Eligible Virtual Deadline First: A Flexible and Accurate Mechanism for Proportional Share Resource Allocation*, 1995
- Linux-Kernel-Dokumentation: [EEVDF Scheduler](https://docs.kernel.org/scheduler/sched-eevdf.html)
- Linux-Kernel-Dokumentation: [CFS Scheduler](https://docs.kernel.org/scheduler/sched-design-CFS.html)