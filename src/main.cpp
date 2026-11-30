// main.cpp - reads commands from standard input, one per line.
// Flags: --quiet (only STATS lines print), --impl=main|alt (structure swap, not wired up yet).
#include <iostream>
#include <string>

#include "team/CommandRunner.h"

int main(int argc, char** argv) {
    bool quiet = false;
    Implementation impl = Implementation::MAIN;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--quiet") quiet = true;
        else if (arg == "--impl=main") {
            impl = Implementation::MAIN;
        } else if (arg == "--impl=alt") {
            impl = Implementation::ALT;
        } else {
            std::cerr << "unknown option " << arg << '\n';
            return 2;
        }
    }

    (void)impl;  // used once the hand-built structures can be swapped

    std::ios::sync_with_stdio(false);
    CommandRunner runner(std::cout, quiet, impl);
    std::string line;
    while (std::getline(std::cin, line)) runner.runLine(line);
    return 0;
}
