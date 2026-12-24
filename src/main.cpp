#include <exception>
#include <iostream>

#include "Simulator.h"

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Call: " << argv[0] << " <scenario.csv>\n";
        return 1;
    }

    try {
        Simulator simulator(loadScenario(argv[1]));
        simulator.run(std::cout);
    } catch (const std::exception& e) {
        // Error while parsing the CSV-File
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }
    return 0;
}
