// CommandRunner.h - reads one command line, calls OrderBook, prints the result.
// Output follows docs/OUTPUT_FORMAT.md exactly.
#ifndef COMMAND_RUNNER_H
#define COMMAND_RUNNER_H

#include <ostream>
#include <string>
#include <vector>

#include "team/OrderBook.h"
#include "team/implementation.h"

class CommandRunner {
public:
    // quiet = true prints only STATS lines (for benchmarks).
    CommandRunner(std::ostream& out, bool quiet, Implementation impl);

    // Handles one input line. Blank lines and # comments are skipped.
    void runLine(const std::string& line);

    const OrderBook& book() const { return book_; }

private:
    void handleLimit(const std::vector<std::string>& w);
    void handleMarket(const std::vector<std::string>& w);
    void handleCancel(const std::vector<std::string>& w);
    void handleBook(const std::vector<std::string>& w);
    void handleHistory(const std::vector<std::string>& w);
    void handleStats();

    void printNewTrades(std::size_t before);
    void print(const std::string& line);

    OrderBook book_;
    std::ostream& out_;
    bool quiet_;
    Implementation impl_;
    long long commandNumber_ = 0;
};

#endif
