// Single test for the whole scheduling.
// Run using: ctest --test-dir build

#include <iostream>
#include <sstream>
#include <string>

#include "Simulator.h"

int main() {
    // Inserts 3 processes with A and B starting instant (0ms) and C starting right after (3ms).
    Simulator simulator({Process("A", 0, 30, 0), Process("B", 0, 30, 0), Process("C", 3, 30, 0)});
    std::ostringstream log;
    simulator.run(log);
    const std::string output = log.str();

    // These lines represent the expected output.
    // Format: time_ms,running,V,process,vruntime,lag,deadline
    const std::string expected[] = {
        "0,A,0,A,0,0,3",
        "0,A,0,B,0,0,3",

        "3,B,1.5,A,3,-1536,6",
        "3,B,1.5,B,0,1536,3",
        "3,B,1.5,C,1.5,0,4.5",

        "6,C,2.5,A,3,-512,6",
        "6,C,2.5,B,3,-512,6",
        "6,C,2.5,C,1.5,1024,4.5",

        "9,A,3.5,A,3,512,6",
        "9,A,3.5,B,3,512,6",
        "9,A,3.5,C,4.5,-1024,7.5",

        "12,B,4.5,A,6,-1536,9",
        "12,B,4.5,B,3,1536,6",
        "12,B,4.5,C,4.5,0,7.5",

        "15,C,5.5,A,6,-512,9",
        "15,C,5.5,B,6,-512,9",
        "15,C,5.5,C,4.5,1024,7.5",
    };

    int failures = 0;
    for (const std::string& line : expected) {
        // Make sure to look for line breaks(\n) while parsing.
        if (output.find('\n' + line + '\n') == std::string::npos) {
            std::cerr << "Missing line: " << line << '\n';
            ++failures;
        }
    }

    if (failures == 0) {
        std::cout << "Test passed.\n";
        return 0;
    }
    std::cerr << failures << " line(s) missing.\n";
    return 1;
}
