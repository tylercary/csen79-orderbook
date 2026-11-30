#ifndef TREE_COUNTERS_H
#define TREE_COUNTERS_H

#include <iostream>

struct TreeCounters {
    unsigned long long comparisons = 0;
    unsigned long long elementsVisited = 0;
    unsigned long long allocations = 0;
    unsigned long long deallocations = 0;
    unsigned long long rotations = 0;

    void reset() {
        comparisons = 0;
        elementsVisited = 0;
        allocations = 0;
        deallocations = 0;
        rotations = 0;
    }

    void print(std::ostream& out) const {
        out << "Comparisons: " << comparisons << '\n';
        out << "Elements visited: " << elementsVisited << '\n';
        out << "Allocations: " << allocations << '\n';
        out << "Deallocations: " << deallocations << '\n';
        out << "Rotations: " << rotations << '\n';
    }
};

#endif