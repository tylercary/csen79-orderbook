// CommandRunner.cpp - parser for the order book commands.
#include "team/CommandRunner.h"

#include <cctype>
#include <sstream>

namespace {

// Splits a line on spaces.
std::vector<std::string> splitWords(const std::string& line) {
    std::istringstream in(line);
    std::vector<std::string> words;
    std::string w;
    while (in >> w) words.push_back(w);
    return words;
}

// Positive whole number, digits only. Returns -1 if invalid.
long long parsePositive(const std::string& s) {
    if (s.empty() || s.size() > 18) return -1;
    for (char c : s)
        if (!std::isdigit(static_cast<unsigned char>(c))) return -1;
    long long v = std::stoll(s);
    return v > 0 ? v : -1;
}

// Price like 50, 50.1 or 50.10, converted to whole cents. Returns -1 if invalid.
long long parsePrice(const std::string& s) {
    std::size_t dot = s.find('.');
    std::string whole = s.substr(0, dot);
    std::string frac = dot == std::string::npos ? "" : s.substr(dot + 1);
    if (whole.empty() || whole.size() > 15 || frac.size() > 2) return -1;
    if (dot != std::string::npos && frac.empty()) return -1;
    for (char c : whole + frac)
        if (!std::isdigit(static_cast<unsigned char>(c))) return -1;
    while (frac.size() < 2) frac += '0';
    long long cents = std::stoll(whole) * 100 + std::stoll(frac);
    return cents > 0 ? cents : -1;
}

}  // namespace

CommandRunner::CommandRunner(std::ostream& out, bool quiet, Implementation impl) : book_(impl), out_(out), quiet_(quiet) {}

void CommandRunner::print(const std::string& line) {
    if (!quiet_) out_ << line << '\n';
}

void CommandRunner::runLine(const std::string& line) {
    std::vector<std::string> w = splitWords(line);
    if (w.empty() || w[0][0] == '#') return;  // blank or comment: not a command

    book_.setCommandNumber(++commandNumber_);

    const std::string& cmd = w[0];
    if (cmd == "BUY" || cmd == "SELL") handleLimit(w);
    else if (cmd == "MARKET") handleMarket(w);
    else if (cmd == "CANCEL") handleCancel(w);
    else if (cmd == "BOOK") handleBook(w);
    else if (cmd == "HISTORY") handleHistory(w);
    else if (cmd == "STATS" && w.size() == 1) handleStats();
    else if (cmd == "STATS") print("ERROR bad command");
    else print("ERROR unknown command");
}

void CommandRunner::printNewTrades(std::size_t before) {
    const auto& log = book_.getTradeLog();
    for (std::size_t i = before; i < log.size(); ++i) {
        const Trade& t = log[i];
        print("TRADE " + t.buyOrderID + " " + t.sellOrderID + " " +
              std::to_string(t.quantity) + " " + formatPrice(t.price));
    }
}

// BUY|SELL <user> <id> <qty> <price>
void CommandRunner::handleLimit(const std::vector<std::string>& w) {
    if (w.size() != 5) { print("ERROR bad command"); return; }
    long long qty = parsePositive(w[3]);
    long long price = parsePrice(w[4]);
    if (parsePositive(w[2]) < 0 || qty < 0 || price < 0) { print("ERROR bad command"); return; }

    Side side = w[0] == "BUY" ? Side::BUY : Side::SELL;
    std::size_t before = book_.getTradeLog().size();
    Quantity left = book_.submitLimit(w[1], w[2], side, qty, price);
    if (left < 0) { print("ERROR duplicate id " + w[2]); return; }

    printNewTrades(before);
    if (left > 0) print("REST " + w[2] + " " + std::to_string(left) + " " + formatPrice(price));
}

// MARKET BUY|SELL <user> <id> <qty>
void CommandRunner::handleMarket(const std::vector<std::string>& w) {
    if (w.size() != 5 || (w[1] != "BUY" && w[1] != "SELL")) { print("ERROR bad command"); return; }
    long long qty = parsePositive(w[4]);
    if (parsePositive(w[3]) < 0 || qty < 0) { print("ERROR bad command"); return; }

    Side side = w[1] == "BUY" ? Side::BUY : Side::SELL;
    std::size_t before = book_.getTradeLog().size();
    Quantity unfilled = book_.submitMarket(w[2], w[3], side, qty);
    if (unfilled < 0) { print("ERROR duplicate id " + w[3]); return; }

    printNewTrades(before);
    if (unfilled > 0) print("UNFILLED " + w[3] + " " + std::to_string(unfilled));
}

// CANCEL <id>
void CommandRunner::handleCancel(const std::vector<std::string>& w) {
    if (w.size() != 2 || parsePositive(w[1]) < 0) { print("ERROR bad command"); return; }
    Quantity remaining = book_.cancelOrder(w[1]);
    if (remaining < 0) print("ERROR unknown order " + w[1]);
    else print("CANCELLED " + w[1] + " " + std::to_string(remaining));
}

// BOOK [depth]: asks lowest first, then bids highest first, then END
void CommandRunner::handleBook(const std::vector<std::string>& w) {
    int depth = 5;
    if (w.size() > 2) { print("ERROR bad command"); return; }
    if (w.size() == 2) {
        long long d = parsePositive(w[1]);
        if (d < 0) { print("ERROR bad command"); return; }
        depth = d > 1000000 ? 1000000 : static_cast<int>(d);
    }
    for (const PriceLevel& p : book_.getSellBook(depth))
        print("ASK " + formatPrice(p.price) + " " + std::to_string(p.totalQuantity) + " " +
              std::to_string(p.orderCount));
    for (const PriceLevel& p : book_.getBuyBook(depth))
        print("BID " + formatPrice(p.price) + " " + std::to_string(p.totalQuantity) + " " +
              std::to_string(p.orderCount));
    print("END");
}

// HISTORY <user> [n]: oldest first, then END
void CommandRunner::handleHistory(const std::vector<std::string>& w) {
    if (w.size() < 2 || w.size() > 3) { print("ERROR bad command"); return; }
    int n = -1;
    if (w.size() == 3) {
        long long v = parsePositive(w[2]);
        if (v < 0) { print("ERROR bad command"); return; }
        n = v > 1000000000 ? 1000000000 : static_cast<int>(v);
    }
    for (const HistoryEntry& e : book_.getHistory(w[1], n)) print(e.description);
    print("END");
}

// STATS: every line starts with "STATS " (always printed, even in quiet mode)
void CommandRunner::handleStats() {
    Statistics s = book_.getStatistics();
    out_ << "STATS orders_placed=" << s.ordersPlaced << " trades=" << s.tradesExecuted
         << " shares=" << s.sharesTraded << " cancels=" << s.ordersCancelled << '\n';
    out_ << "STATS ";
    book_.getTradeLog().stats().print(out_, "trade_log");
    TreeCounters tc = book_.getTreeCounters();
    out_ << "STATS tree: comparisons=" << tc.comparisons << " visits=" << tc.elementsVisited
         << " allocations=" << tc.allocations << " deallocations=" << tc.deallocations
         << " rotations=" << tc.rotations << "\n";
    out_ << "STATS ";
    OrderList<Order>::stats().print(out_, std::string("order_list(") + ORDER_LIST_NAME + ")");
}
