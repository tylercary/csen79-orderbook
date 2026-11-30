#ifndef ORDER_BOOK_H
#define ORDER_BOOK_H

#include <string>
#include <map>
#include <list>
#include <vector>
#include <functional>
#include <memory>
#include "team/dyn_array.h"
#include "team/bintree.h"
#include "team/avltree.h"

using Price = long long;     // price in cents
using Quantity = long long;

template <typename T>
using OrderList = std::list<T>;

template <typename K, typename V>
using IndexMap = std::map<K, V>;

template <typename T>
using HistoryVector = team::DynArray<T>;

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

struct PriceLevelEntry {
    Price price;
    std::shared_ptr<OrderList<Order>> orders;

    PriceLevelEntry(Price p = 0,std::shared_ptr<OrderList<Order>> o = nullptr) : price(p), orders(o ? o : std::make_shared<OrderList<Order>>()) {}

    bool operator<(const PriceLevelEntry& other) const {
        return price < other.price;
    }

    bool operator>(const PriceLevelEntry& other) const {
        return price > other.price;
    }

    bool operator==(const PriceLevelEntry& other) const {
        return price == other.price;
    }
};

struct Statistics {
    long long ordersPlaced = 0;
    long long tradesExecuted = 0;
    long long sharesTraded = 0;
    long long ordersCancelled = 0;
};


// Formats cents as dollars with two decimals, e.g. 5020 -> "50.20".
std::string formatPrice(Price cents);

class OrderBook {

private:

    using PriceTree = binary_tree_node<PriceLevelEntry>;

    PriceTree* buyOrders = nullptr;
    PriceTree* sellOrders = nullptr;
    struct OrderLocation {
        bool isBuy;
        Price price;
        OrderList<Order>::iterator position;
    };
    PriceLevelEntry* findPriceLevel(PriceTree* root, Price price);
    PriceTree* findBestBuy();
    PriceTree* findBestSell();
    // void clearPriceLevels();

    IndexMap<std::string, OrderLocation> orderIndex;
    IndexMap<std::string, bool> usedIDs;

    IndexMap<std::string, HistoryVector<HistoryEntry>> userHistory;

    HistoryVector<Trade> tradeLog;

    Statistics stats;

    long long commandNumber = 0;  // used to label HISTORY lines as #<n>

    void addHistory(const std::string& user, const std::string& description);

    void restOrder(Order order);

    void removeOrder(const std::string& id, const OrderLocation& location);

    void recordTrade(const Order& incoming, const Order& resting, Quantity quantity, Price price);

    void matchBuy(Order& incoming);

    void matchSell(Order& incoming);

public:
    OrderBook() = default;
    OrderBook(const OrderBook&) = delete;
    OrderBook& operator=(const OrderBook&) = delete;
    ~OrderBook();
    
    // Set by the parser before each command, for HISTORY numbering.
    void setCommandNumber(long long n);

    // Returns the quantity left resting on the book, or -1 if rejected.
    Quantity submitLimit(const std::string& user, const std::string& id, Side side, Quantity quantity, Price price);

    // Returns the unfilled quantity (discarded), or -1 if rejected.
    Quantity submitMarket(const std::string& user, const std::string& id, Side side, Quantity quantity);

    // Returns the remaining quantity that was cancelled, or -1 if the order is not resting.
    Quantity cancelOrder(const std::string& id);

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
