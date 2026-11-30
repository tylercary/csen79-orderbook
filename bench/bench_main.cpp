// bench_main.cpp - times the app on the workload files and writes results.csv.
//
//   ./build/bench [--dir workloads] [--out results.csv] [--runs 5] [--impl main]
//                 [--team team] [--sizes 1000,10000,100000,1000000]
//
// Each file is loaded before timing starts. The timed part replays every line
// through a fresh CommandRunner in quiet mode (nothing printed), using the kit's
// median_ns: one warm-up run, then the median of --runs runs.
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "kit/bench.h"
#include "team/CommandRunner.h"

int main(int argc, char** argv) {
    std::string dir = "workloads", out = "results.csv", impl = "main", team = "team";
    std::vector<std::string> sizes = {"1000", "10000", "100000", "1000000"};
    int runs = 5;

    // Read command-line options.
    for (int i = 1; i + 1 < argc; i += 2) {
        std::string key = argv[i], val = argv[i + 1];
        if (key == "--dir") dir = val;
        else if (key == "--out") out = val;
        else if (key == "--runs") runs = std::stoi(val);
        else if (key == "--impl") impl = val;
        else if (key == "--team") team = val;
        else if (key == "--sizes") {
            sizes.clear();
            std::stringstream ss(val);
            for (std::string s; std::getline(ss, s, ',');) sizes.push_back(s);
        } else {
            std::cerr << "unknown option " << key << '\n';
            return 2;
        }
    }

    kit::CsvWriter csv(out);
    std::ostream discard(nullptr);  // quiet mode prints nothing, but the runner needs a stream

    for (const std::string w : {"W1", "W2", "W3"}) {
        for (const std::string& n : sizes) {
            std::string path = dir + "/" + w + "_" + n + ".txt";
            std::vector<std::string> lines;
            try {
                lines = kit::read_lines(path);  // load BEFORE timing
            } catch (const std::exception& e) {
                std::cerr << "skipping " << path << ": " << e.what() << '\n';
                continue;
            }

            std::unique_ptr<CommandRunner> runner;
            kit::Counters total;

            double ns = kit::median_ns(
                runs,
                [&] { OrderList<Order>::reset_stats(); runner = std::make_unique<CommandRunner>(discard, true, impl == "alt" ? Implementation::ALT : Implementation::MAIN); },  // untimed: fresh app
                [&] { for (const auto& line : lines) runner->runLine(line); },      // timed: replay
                [&] {
                    total += runner->book().getTradeLog().stats();

                    TreeCounters tc = runner->book().getTreeCounters();

                    total.comparisons += tc.comparisons;
                    total.visits += tc.elementsVisited;
                    total.allocations += tc.allocations;
                    total.extra["deallocations"] += tc.deallocations;
                    total.extra["rotations"] += tc.rotations;

                    const kit::Counters& lc = OrderList<Order>::stats();
                    total.extra["list_visits"] += lc.visits;
                    total.extra["list_comparisons"] += lc.comparisons;
                    total.extra["list_allocations"] += lc.allocations;
                });

            // Store one run's worth of counters.
            kit::Counters perRun;
            perRun.comparisons = total.comparisons / runs;
            perRun.visits = total.visits / runs;
            perRun.allocations = total.allocations / runs;
            perRun.moves = total.moves / runs;
            for (const auto& [k, v] : total.extra) perRun.extra[k] = v / runs;

            const std::string label = impl + "+" + ORDER_LIST_NAME;  // e.g. main+dlist
            csv.row({team, "orderbook", w, label, lines.size(), "replay", runs, ns, perRun});
            std::cout << w << " n=" << lines.size() << " impl=" << label << "  median "
                      << ns / 1e6 << " ms  (" << ns / lines.size() << " ns/op)\n";
        }
    }
    std::cout << "wrote " << out << '\n';
    return 0;
}
