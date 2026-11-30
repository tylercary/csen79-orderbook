
#ifndef ORDER_BOOK_H
#define ORDER_BOOK_H

#include <string>
#include <map>
#include <vector>
#include <memory>
#include <functional>

#include "team/dyn_array.h"
#include "team/dlist.h"
#include "team/linked_queue.h"
#include "team/bintree.h"
#include "team/avltree.h"
#include "team/TreeCounters.h"
#include "team/implementation.h"

using Price = long long;
using Quantity = long long;

// Orders waiting at one price level. Hand-built DList by default.
// Build with -DORDER_LIST=queue to use the singly linked LinkedQueue instead.
#ifdef ORDER_LIST_QUEUE
template <typename T>
using OrderList = team::LinkedQueue<T>;
#define ORDER_LIST_NAME "queue"
#else
template <typename T>
using OrderList = team::DList<T>;
#define ORDER_LIST_NAME "dlist"
#endif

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

    PriceLevelEntry(
        Price p = 0,
        std::shared_ptr<OrderList<Order>> o = nullptr
    )
        : price(p),
          orders(o ? o : std::make_shared<OrderList<Order>>()) {}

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

std::string formatPrice(Price cents);


// Common interface
class OrderBookInterface {
public:
    virtual ~OrderBookInterface() = default;

    virtual void setCommandNumber(long long n) = 0;

    virtual Quantity submitLimit(
        const std::string&, const std::string&,
        Side, Quantity, Price
    ) = 0;

    virtual Quantity submitMarket(
        const std::string&, const std::string&,
        Side, Quantity
    ) = 0;

    virtual Quantity cancelOrder(const std::string&) = 0;

    virtual std::vector<PriceLevel> getBuyBook(int) const = 0;
    virtual std::vector<PriceLevel> getSellBook(int) const = 0;

    virtual std::vector<HistoryEntry> getHistory(
        const std::string&, int
    ) const = 0;

    virtual const HistoryVector<Trade>& getTradeLog() const = 0;

    virtual Statistics getStatistics() const = 0;
    virtual void resetStatistics() = 0;

    virtual int getBuyOrderCount() const = 0;
    virtual int getSellOrderCount() const = 0;
    virtual int getRestingOrderCount() const = 0;

    virtual TreeCounters getTreeCounters() const = 0;
};


// Templated implementation
template <typename TreeNode>
class OrderBookImplementation : public OrderBookInterface {
private:
    using PriceTree = TreeNode;

    PriceTree* buyOrders = nullptr;
    PriceTree* sellOrders = nullptr;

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
    mutable TreeCounters treeCounters;
    long long commandNumber = 0;

    PriceLevelEntry* findPriceLevel(PriceTree*, Price);

    PriceTree* findBestBuy();
    PriceTree* findBestSell();

    void addHistory(const std::string&, const std::string&);
    void restOrder(Order);
    void removeOrder(const std::string&, const OrderLocation&);
    void recordTrade(const Order&, const Order&, Quantity, Price);

    void matchBuy(Order&);
    void matchSell(Order&);

public:
    ~OrderBookImplementation();

    void setCommandNumber(long long n) override;

    Quantity submitLimit(
        const std::string&, const std::string&,
        Side, Quantity, Price
    ) override;

    Quantity submitMarket(
        const std::string&, const std::string&,
        Side, Quantity
    ) override;

    Quantity cancelOrder(const std::string&) override;

    std::vector<PriceLevel> getBuyBook(int) const override;
    std::vector<PriceLevel> getSellBook(int) const override;

    std::vector<HistoryEntry> getHistory(
        const std::string&, int = -1
    ) const override;

    const HistoryVector<Trade>& getTradeLog() const override;

    Statistics getStatistics() const override;
    void resetStatistics() override;

    int getBuyOrderCount() const override;
    int getSellOrderCount() const override;
    int getRestingOrderCount() const override;

    TreeCounters getTreeCounters() const override;
};


// Public OrderBook wrapper
class OrderBook {
private:
    std::unique_ptr<OrderBookInterface> implementation_;

public:
    explicit OrderBook(Implementation impl = Implementation::MAIN);

    OrderBook(const OrderBook&) = delete;
    OrderBook& operator=(const OrderBook&) = delete;

    ~OrderBook() = default;

    void setCommandNumber(long long n);

    Quantity submitLimit(
        const std::string&, const std::string&,
        Side, Quantity, Price
    );

    Quantity submitMarket(
        const std::string&, const std::string&,
        Side, Quantity
    );

    Quantity cancelOrder(const std::string&);

    std::vector<PriceLevel> getBuyBook(int) const;
    std::vector<PriceLevel> getSellBook(int) const;

    std::vector<HistoryEntry> getHistory(const std::string&, int = -1) const;

    const HistoryVector<Trade>& getTradeLog() const;

    Statistics getStatistics() const;
    void resetStatistics();

    int getBuyOrderCount() const;
    int getSellOrderCount() const;
    int getRestingOrderCount() const;

    TreeCounters getTreeCounters() const;
};

#endif
