// main.cpp - reads commands from standard input, one per line.
// Flags: --quiet (only STATS lines print), --impl=main|alt (structure swap, not wired up yet).
#include <iostream>
#include <string>

#include "team/CommandRunner.h"

int main(int argc, char** argv) {
    bool quiet = false;
    std::string impl = "main";
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--quiet") quiet = true;
        else if (arg.rfind("--impl=", 0) == 0) impl = arg.substr(7);
        else {
            std::cerr << "unknown option " << arg << '\n';
            return 2;
        }
    }

    (void)impl;  // used once the hand-built structures can be swapped

    std::ios::sync_with_stdio(false);
    CommandRunner runner(std::cout, quiet);
    std::string line;
    while (std::getline(std::cin, line)) runner.runLine(line);
    return 0;
}
