#include "Process.h"

#include <algorithm>
#include <utility>

// Mapping for nice values to their weight from -20 to 19.
static const int kNiceToWeight[40] = {
    88761, 71755, 56483, 46273, 36291,  // -20 to -16
    29154, 23254, 18705, 14949, 11916,  // -15 to -11
     9548,  7620,  6100,  4904,  3906,  // -10 to  -6
     3121,  2501,  1991,  1586,  1277,  //  -5 to  -1
     1024,   820,   655,   526,   423,  //   0 to   4
      335,   272,   215,   172,   137,  //   5 to   9
      110,    87,    70,    56,    45,  //  10 to  14
       36,    29,    23,    18,    15,  //  15 to  19
};

int weightFromNice(int nice) {
    // std::clamp maps the value to the nearest number between -20 and 19 even if it's beyond or below that.
    nice = std::clamp(nice, -20, 19);
    return kNiceToWeight[nice + 20];  // Nice -20 steht an Index 0
}

Process::Process(std::string name, int arrivalMs, int burstMs, int nice)
    : name(std::move(name)),
      arrivalMs(arrivalMs),
      burstMs(burstMs),
      nice(nice),
      weight(weightFromNice(nice)),
      remainingMs(burstMs) {}
