#ifndef ORDER_BOOK_H
#define ORDER_BOOK_H

#include <string>
#include <map>
#include <list>
#include <vector>
#include <functional>
#include "team/dyn_array.h"

using Price = long long;
using Quantity = long long;

enum class Side {
    BUY,
    SELL
};

struct Order {
    std::string user;
    std::string id;
    Side side;
    Quantity quantity;
    Price price;
};

struct Trade {
    std::string buyUser;
    std::string sellUser;
    std::string buyOrderID;
    std::string sellOrderID;
    Quantity quantity;
    Price price;
};

struct HistoryEntry {
    std::string description;
};

struct PriceLevel {
    Price price;
    Quantity totalQuantity;
    int orderCount;
};

struct Statistics {
    long long ordersPlaced = 0;
    long long tradesExecuted = 0;
    long long sharesTraded = 0;
    long long ordersCancelled = 0;
};

template <typename T>
using OrderList = std::list<T>;

template <typename K, typename V>
using IndexMap = std::map<K, V>;

template <typename T>
using HistoryVector = team::DynArray<T>;

class OrderBook {

private:

    using BuyLevels = std::map<Price, OrderList<Order>, std::greater<Price>>;

    using SellLevels = std::map<Price, OrderList<Order>>;

    BuyLevels buyOrders;
    SellLevels sellOrders;

    struct OrderLocation {
        bool isBuy;
        Price price;
        OrderList<Order>::iterator position;
    };

    IndexMap<std::string, OrderLocation> orderIndex;
    IndexMap<std::string, bool> usedIDs;

    IndexMap<std::string, HistoryVector<HistoryEntry>> userHistory;

    HistoryVector<Trade> tradeLog;

    Statistics stats;

    void addHistory(const std::string& user, const std::string& description);

    void restOrder(Order order);

    void removeOrder(const std::string& id, const OrderLocation& location);

    void recordTrade(const Order& incoming, const Order& resting, Quantity quantity, Price price);

    void matchBuy(Order& incoming);

    void matchSell(Order& incoming);

public:

    bool submitLimit(const std::string& user, const std::string& id, Side side, Quantity quantity, Price price);

    bool submitMarket(const std::string& user, const std::string& id, Side side, Quantity quantity);

    bool cancelOrder(const std::string& id);

    std::vector<PriceLevel> getBuyBook(int depth) const;

    std::vector<PriceLevel> getSellBook(int depth) const;

    std::vector<HistoryEntry> getHistory(const std::string& user, int n = -1) const;

    const HistoryVector<Trade>& getTradeLog() const;

    Statistics getStatistics() const;

    void resetStatistics();

    int getBuyOrderCount() const;

    int getSellOrderCount() const;

    int getRestingOrderCount() const;
};

#endif