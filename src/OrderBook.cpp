// CUSTOM STRUCTURES MUST BE ADDED, WILL MODIFY CONTAINER INTERFACE
#include "team/OrderBook.h"
#include <string>
#include <vector>
#include <algorithm>

// --------------------------------------------------
// PRICE FORMATTING
// --------------------------------------------------
std::string formatPrice(Price cents) {
    std::string frac = std::to_string(cents % 100);
    if (frac.size() < 2) frac = "0" + frac;
    return std::to_string(cents / 100) + "." + frac;
}

// --------------------------------------------------
// HISTORY HELPER
// --------------------------------------------------
void OrderBook::setCommandNumber(long long n) {
    commandNumber = n;
}

// Every history line starts with the command number, e.g. "#12 FILL 8 50 50.20".
void OrderBook::addHistory(const std::string& user, const std::string& description) {
    userHistory[user].push_back({"#" + std::to_string(commandNumber) + " " + description});
}

// --------------------------------------------------
// ADD ORDER TO BOOK
// --------------------------------------------------
void OrderBook::restOrder(Order order) {
    if (order.side == Side::BUY) {
        auto& level = buyOrders[order.price];
        level.push_back(order);
        auto position = level.end();
        --position;
        orderIndex[order.id] = {
            true,
            order.price,
            position
        };
    }
    else {
        auto& level = sellOrders[order.price];
        level.push_back(order);
        auto position = level.end();
        --position;
        orderIndex[order.id] = {
            false,
            order.price,
            position
        };
    }
}

// --------------------------------------------------
// REMOVE COMPLETED ORDER
// --------------------------------------------------
void OrderBook::removeOrder(const std::string& id, const OrderLocation& location) {
    if (location.isBuy) {
        auto level = buyOrders.find(location.price);
        if (level != buyOrders.end()) {
            level->second.erase(location.position);
            if (level->second.empty()) buyOrders.erase(level);
        }
    }
    else {
        auto level = sellOrders.find(location.price);
        if (level != sellOrders.end()) {
            level->second.erase(location.position);
            if (level->second.empty()) sellOrders.erase(level);
        }
    }
    orderIndex.erase(id);
}

// --------------------------------------------------
// RECORD A FILL
// --------------------------------------------------
void OrderBook::recordTrade(const Order& incoming, const Order& resting, Quantity quantity, Price price) {
    Trade trade;
    trade.quantity = quantity;
    trade.price = price;
    if (incoming.side == Side::BUY) {
        trade.buyUser = incoming.user;
        trade.sellUser = resting.user;
        trade.buyOrderID = incoming.id;
        trade.sellOrderID = resting.id;
    }
    else {
        trade.buyUser = resting.user;
        trade.sellUser = incoming.user;
        trade.buyOrderID = resting.id;
        trade.sellOrderID = incoming.id;
    }
    tradeLog.push_back(trade);

    // One FILL line for each side, each with its own order id.
    std::string fill = " " + std::to_string(quantity) + " " + formatPrice(price);
    addHistory(incoming.user, "FILL " + incoming.id + fill);
    addHistory(resting.user, "FILL " + resting.id + fill);

    stats.tradesExecuted++;
    stats.sharesTraded += quantity;
}

// --------------------------------------------------
// MATCH BUY ORDER
// --------------------------------------------------
void OrderBook::matchBuy(Order& incoming) {
    while (incoming.quantity > 0 &&
            !sellOrders.empty()) {
        auto level = sellOrders.begin();
        Price bestPrice = level->first;
        // Buy limit cannot pay more than its price.
        if (incoming.side == Side::BUY &&
            incoming.price > 0 &&
            bestPrice > incoming.price) {
            break;
        }
        auto& queue = level->second;
        Order& resting = queue.front();
        Quantity filled = std::min(incoming.quantity, resting.quantity);
        incoming.quantity -= filled;
        resting.quantity -= filled;
        recordTrade(
            incoming,
            resting,
            filled,
            bestPrice
        );
        if (resting.quantity == 0) {
            std::string restingID = resting.id;
            OrderLocation location = orderIndex.at(restingID);
            removeOrder(restingID, location);
        }
    }
}

// --------------------------------------------------
// MATCH SELL ORDER
// --------------------------------------------------
void OrderBook::matchSell(Order& incoming) {
    while (incoming.quantity > 0 &&
            !buyOrders.empty()) {
        auto level = buyOrders.begin();
        Price bestPrice = level->first;
        // Sell limit cannot accept less than its price.
        if (incoming.side == Side::SELL && incoming.price > 0 && bestPrice < incoming.price) break;
        auto& queue = level->second;
        Order& resting = queue.front();
        Quantity filled = std::min(incoming.quantity, resting.quantity);
        incoming.quantity -= filled;
        resting.quantity -= filled;
        recordTrade(
            incoming,
            resting,
            filled,
            bestPrice
        );

        if (resting.quantity == 0) {
            std::string restingID = resting.id;
            OrderLocation location = orderIndex.at(restingID);
            removeOrder(restingID, location);
        }
    }
}

// --------------------------------------------------
// LIMIT ORDER
// --------------------------------------------------
Quantity OrderBook::submitLimit(const std::string& user, const std::string& id, Side side, Quantity quantity, Price price) {
    if (usedIDs.count(id) ||
        quantity <= 0 ||
        price <= 0) {
        return -1;
    }

    usedIDs[id] = true;
    Order incoming {
        user,
        id,
        side,
        quantity,
        price
    };
    stats.ordersPlaced++;
    addHistory(user, "PLACE " + id + (side == Side::BUY ? " BUY " : " SELL ") +
                     std::to_string(quantity) + " " + formatPrice(price));

    if (side == Side::BUY) {
        matchBuy(incoming);
    }
    else {
        matchSell(incoming);
    }

    // Rest any unfilled quantity.
    if (incoming.quantity > 0) {
        restOrder(incoming);
    }

    return incoming.quantity;
}

// --------------------------------------------------
// MARKET ORDER
// --------------------------------------------------

Quantity OrderBook::submitMarket(const std::string& user, const std::string& id, Side side, Quantity quantity) {
    if (usedIDs.count(id) || quantity <= 0) {
        return -1;
    }
    usedIDs[id] = true;

    // Price zero means no price restriction.
    Order incoming {
        user,
        id,
        side,
        quantity,
        0
    };

    stats.ordersPlaced++;

    addHistory(user, "PLACE " + id + (side == Side::BUY ? " BUY " : " SELL ") +
                     std::to_string(quantity) + " MKT");

    if (side == Side::BUY) {
        matchBuy(incoming);
    }
    else {
        matchSell(incoming);
    }

    // Market order leftovers are discarded.
    if (incoming.quantity > 0) {
        addHistory(user, "UNFILLED " + id + " " + std::to_string(incoming.quantity));
    }
    return incoming.quantity;
}

// --------------------------------------------------
// CANCEL ORDER
// --------------------------------------------------
Quantity OrderBook::cancelOrder(const std::string& id) {
    auto found = orderIndex.find(id);

    if (found == orderIndex.end()) {
        return -1;
    }

    OrderLocation location = found->second;
    std::string user = location.position->user;
    Quantity remaining = location.position->quantity;

    removeOrder(id, location);
    stats.ordersCancelled++;
    addHistory(user, "CANCEL " + id + " " + std::to_string(remaining));

    return remaining;
}

// --------------------------------------------------
// BOOK DEPTH
//
// Returns the best N price levels on each side.
// No sorting of the entire book is necessary.
// --------------------------------------------------
std::vector<PriceLevel> OrderBook::getBuyBook(int depth) const {
    std::vector<PriceLevel> result;

    if (depth <= 0) return result;

    for (const auto& level : buyOrders) {

        if ((int)result.size() >= depth) break;

        Quantity total = 0;

        for (const auto& order : level.second) {
            total += order.quantity;
        }

        result.push_back({level.first, total, (int)level.second.size()});
    }

    return result;
}

std::vector<PriceLevel> OrderBook::getSellBook(int depth) const {

    std::vector<PriceLevel> result;

    if (depth <= 0) return result;

    for (const auto& level : sellOrders) {

        if ((int)result.size() >= depth) break;

        Quantity total = 0;

        for (const auto& order : level.second) {
            total += order.quantity;
        }

        result.push_back({
            level.first,
            total,
            (int)level.second.size()
        });
    }

    return result;
}

// --------------------------------------------------
// USER HISTORY
// --------------------------------------------------
std::vector<HistoryEntry> OrderBook::getHistory(const std::string& user, int n) const {
    std::vector<HistoryEntry> result;

    auto found = userHistory.find(user);

    if (found == userHistory.end()) {
        return result;
    }

    const auto& history = found->second;

    int start = 0;

    if (n >= 0 && n < (int)history.size()) {
        start = (int)history.size() - n;
    }

    for (int i = start; i < (int)history.size(); i++) {
        result.push_back(history[i]);
    }

    return result;
}

// --------------------------------------------------
// TRADE HISTORY
// --------------------------------------------------

const HistoryVector<Trade>& OrderBook::getTradeLog() const {
    return tradeLog;
}

// --------------------------------------------------
// STATISTICS
// --------------------------------------------------

Statistics OrderBook::getStatistics() const {
    return stats;
}

void OrderBook::resetStatistics() {
    stats = Statistics{};
}

// --------------------------------------------------
// CONTAINER SIZE HELPERS
// --------------------------------------------------

int OrderBook::getBuyOrderCount() const {
    return (int)buyOrders.size();
}

int OrderBook::getSellOrderCount() const {
    return (int)sellOrders.size();
}

int OrderBook::getRestingOrderCount() const {
    return (int)orderIndex.size();
}
