// CommandRunner.h - reads one command line, calls OrderBook, prints the result.
// Output follows docs/OUTPUT_FORMAT.md exactly.
#ifndef COMMAND_RUNNER_H
#define COMMAND_RUNNER_H

#include <ostream>
#include <string>
#include <vector>

#include "team/OrderBook.h"

class CommandRunner {
public:
    // quiet = true prints only STATS lines (for benchmarks).
    CommandRunner(std::ostream& out, bool quiet = false);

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

    void printNewTrades(std::size_t before);  // TRADE lines added since `before`
    void print(const std::string& line);      // skipped in quiet mode

    OrderBook book_;
    std::ostream& out_;
    bool quiet_;
    long long commandNumber_ = 0;
};

#endif
