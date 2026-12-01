// array_bench.cpp - DynArray vs std::vector on the history workload:
// append N history-sized entries, then read the last 10, timed with median_ns.
#include <iostream>
#include <string>
#include <vector>

#include "kit/bench.h"
#include "team/dyn_array.h"

struct Entry {
    std::string description;  // same shape as HistoryEntry
};

template <typename Array>
double timeAppends(std::size_t n, kit::Counters* counters) {
    Array a;
    return kit::median_ns(
        5,
        [&] { a = Array(); },
        [&] {
            for (std::size_t i = 0; i < n; ++i) a.push_back(Entry{"#12 FILL 8 50 50.20"});
            volatile std::size_t sink = a[a.size() - 10].description.size();
            (void)sink;
        },
        [&] {
            if constexpr (!std::is_same_v<Array, std::vector<Entry>>)
                if (counters) *counters = a.stats();
        });
}

int main(int argc, char** argv) {
    std::string out = argc > 1 ? argv[1] : "results_arrays.csv";
    kit::CsvWriter csv(out);
    for (std::size_t n : {1000, 10000, 100000, 1000000}) {
        kit::Counters dyn;
        double d = timeAppends<team::DynArray<Entry>>(n, &dyn);
        double v = timeAppends<std::vector<Entry>>(n, nullptr);
        csv.row({"team", "orderbook", "history", "dynarray", n, "append", 5, d, dyn});
        csv.row({"team", "orderbook", "history", "std_vector", n, "append", 5, v, kit::Counters{}});
        std::cout << "n=" << n << "  DynArray " << d / n << " ns/append  (" << dyn.allocations
                  << " allocations)   std::vector " << v / n << " ns/append   ratio "
                  << d / v << "x\n";
    }
    std::cout << "wrote " << out << '\n';
}
