
#include "team/OrderBook.h"

#include <string>
#include <vector>
#include <algorithm>
#include <type_traits>

// --------------------------------------------------
// TREE OPERATION HELPERS
// --------------------------------------------------

template <typename TreeNode>
TreeNode* insertNode(
    TreeNode* root,
    const PriceLevelEntry& value,
    TreeCounters* counters
) {
    if constexpr (std::is_same_v<
        TreeNode,
        avl_tree::binary_tree_node<PriceLevelEntry>
    >) {
        return avl_tree::avl_insert(root, value, counters);
    } else {
        return bst_insert(root, value, counters);
    }
}

template <typename TreeNode>
TreeNode* removeNode(
    TreeNode* root,
    const PriceLevelEntry& value,
    TreeCounters* counters
) {
    if constexpr (std::is_same_v<
        TreeNode,
        avl_tree::binary_tree_node<PriceLevelEntry>
    >) {
        return avl_tree::avl_remove(root, value, counters);
    } else {
        return bst_remove(root, value, counters);
    }
}

template <typename TreeNode>
void clearTree(TreeNode*& root, TreeCounters* counters) {
    if constexpr (std::is_same_v<
        TreeNode,
        avl_tree::binary_tree_node<PriceLevelEntry>
    >) {
        avl_tree::tree_clear(root, counters);
    } else {
        tree_clear(root, counters);
    }
}

template <typename TreeNode>
std::size_t countTree(TreeNode* root, TreeCounters* counters) {
    if constexpr (std::is_same_v<
        TreeNode,
        avl_tree::binary_tree_node<PriceLevelEntry>
    >) {
        return avl_tree::tree_size(root, counters);
    } else {
        return tree_size(root, counters);
    }
}

template <typename TreeNode, typename Process>
void traverseTree(Process process, TreeNode* root, TreeCounters* counters) {
    if constexpr (std::is_same_v<
        TreeNode,
        avl_tree::binary_tree_node<PriceLevelEntry>
    >) {
        avl_tree::inorder(process, root, counters);
    } else {
        ::inorder(process, root, counters);
    }
}


// --------------------------------------------------
// PRICE FORMATTING
// --------------------------------------------------

std::string formatPrice(Price cents) {
    std::string frac = std::to_string(cents % 100);

    if (frac.size() < 2)
        frac = "0" + frac;

    return std::to_string(cents / 100) + "." + frac;
}


// --------------------------------------------------
// FIND PRICE LEVEL
// --------------------------------------------------

template <typename TreeNode>
PriceLevelEntry*
OrderBookImplementation<TreeNode>::findPriceLevel(
    typename OrderBookImplementation<TreeNode>::PriceTree* root,
    Price price
) {
    while (root != nullptr) {

        treeCounters.elementsVisited++;
        treeCounters.comparisons++;

        if (price < root->data().price) {
            root = root->left();
        }
        else {
            treeCounters.comparisons++;

            if (price > root->data().price) {
                root = root->right();
            }
            else {
                return &root->data();
            }
        }
    }

    return nullptr;
}


// --------------------------------------------------
// FIND BEST BUY
// --------------------------------------------------

template <typename TreeNode>
typename OrderBookImplementation<TreeNode>::PriceTree*
OrderBookImplementation<TreeNode>::findBestBuy() {

    if (buyOrders == nullptr)
        return nullptr;

    PriceTree* current = buyOrders;

    while (current->right() != nullptr) {
        treeCounters.elementsVisited++;
        current = current->right();
    }

    treeCounters.elementsVisited++;
    return current;
}


// --------------------------------------------------
// FIND BEST SELL
// --------------------------------------------------

template <typename TreeNode>
typename OrderBookImplementation<TreeNode>::PriceTree*
OrderBookImplementation<TreeNode>::findBestSell() {

    if (sellOrders == nullptr)
        return nullptr;

    PriceTree* current = sellOrders;

    while (current->left() != nullptr) {
        treeCounters.elementsVisited++;
        current = current->left();
    }

    treeCounters.elementsVisited++;
    return current;
}


// --------------------------------------------------
// DESTRUCTOR
// --------------------------------------------------

template <typename TreeNode>
OrderBookImplementation<TreeNode>::~OrderBookImplementation() {
    clearTree(buyOrders, &treeCounters);
    clearTree(sellOrders, &treeCounters);
}


// --------------------------------------------------
// HISTORY
// --------------------------------------------------

template <typename TreeNode>
void OrderBookImplementation<TreeNode>::setCommandNumber(long long n) {
    commandNumber = n;
}

template <typename TreeNode>
void OrderBookImplementation<TreeNode>::addHistory(
    const std::string& user,
    const std::string& description
) {
    userHistory[user].push_back({
        "#" + std::to_string(commandNumber) + " " + description
    });
}


// --------------------------------------------------
// ADD ORDER TO BOOK
// --------------------------------------------------

template <typename TreeNode>
void OrderBookImplementation<TreeNode>::restOrder(Order order) {

    PriceTree*& root =
        (order.side == Side::BUY) ? buyOrders : sellOrders;

    PriceLevelEntry* level =
        findPriceLevel(root, order.price);

    if (level == nullptr) {

        PriceLevelEntry newLevel(order.price);

        root = insertNode(
            root,
            newLevel,
            &treeCounters
        );

        level = findPriceLevel(root, order.price);
    }

    level->orders->push_back(order);

    auto position = level->orders->end();
    --position;

    orderIndex[order.id] = {
        order.side == Side::BUY,
        order.price,
        position
    };
}


// --------------------------------------------------
// REMOVE ORDER
// --------------------------------------------------

template <typename TreeNode>
void OrderBookImplementation<TreeNode>::removeOrder(
    const std::string& id,
    const OrderLocation& location
) {

    PriceTree*& root =
        location.isBuy ? buyOrders : sellOrders;

    PriceLevelEntry* level =
        findPriceLevel(root, location.price);

    if (level != nullptr) {

        level->orders->erase(location.position);

        if (level->orders->empty()) {

            root = removeNode(
                root,
                PriceLevelEntry(location.price),
                &treeCounters
            );
        }
    }

    orderIndex.erase(id);
}


// --------------------------------------------------
// RECORD TRADE
// --------------------------------------------------

template <typename TreeNode>
void OrderBookImplementation<TreeNode>::recordTrade(
    const Order& incoming,
    const Order& resting,
    Quantity quantity,
    Price price
) {

    Trade trade;

    trade.quantity = quantity;
    trade.price = price;

    if (incoming.side == Side::BUY) {

        trade.buyUser = incoming.user;
        trade.sellUser = resting.user;

        trade.buyOrderID = incoming.id;
        trade.sellOrderID = resting.id;

    } else {

        trade.buyUser = resting.user;
        trade.sellUser = incoming.user;

        trade.buyOrderID = resting.id;
        trade.sellOrderID = incoming.id;
    }

    tradeLog.push_back(trade);

    std::string fill =
        " " + std::to_string(quantity) +
        " " + formatPrice(price);

    addHistory(
        incoming.user,
        "FILL " + incoming.id + fill
    );

    addHistory(
        resting.user,
        "FILL " + resting.id + fill
    );

    stats.tradesExecuted++;
    stats.sharesTraded += quantity;
}


// --------------------------------------------------
// MATCH BUY
// --------------------------------------------------

template <typename TreeNode>
void OrderBookImplementation<TreeNode>::matchBuy(Order& incoming) {

    while (incoming.quantity > 0 && sellOrders != nullptr) {

        PriceTree* level = findBestSell();

        Price bestPrice = level->data().price;

        if (incoming.price > 0 &&
            bestPrice > incoming.price) {
            break;
        }

        auto& queue = *level->data().orders;

        Order& resting = queue.front();

        Quantity filled = std::min(
            incoming.quantity,
            resting.quantity
        );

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

            OrderLocation location =
                orderIndex.at(restingID);

            removeOrder(restingID, location);
        }
    }
}


// --------------------------------------------------
// MATCH SELL
// --------------------------------------------------

template <typename TreeNode>
void OrderBookImplementation<TreeNode>::matchSell(Order& incoming) {

    while (incoming.quantity > 0 && buyOrders != nullptr) {

        PriceTree* level = findBestBuy();

        Price bestPrice = level->data().price;

        if (incoming.price > 0 &&
            bestPrice < incoming.price) {
            break;
        }

        auto& queue = *level->data().orders;

        Order& resting = queue.front();

        Quantity filled = std::min(
            incoming.quantity,
            resting.quantity
        );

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

            OrderLocation location =
                orderIndex.at(restingID);

            removeOrder(restingID, location);
        }
    }
}


// --------------------------------------------------
// LIMIT ORDER
// --------------------------------------------------

template <typename TreeNode>
Quantity OrderBookImplementation<TreeNode>::submitLimit(
    const std::string& user,
    const std::string& id,
    Side side,
    Quantity quantity,
    Price price
) {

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

    addHistory(
        user,
        "PLACE " + id +
        (side == Side::BUY ? " BUY " : " SELL ") +
        std::to_string(quantity) + " " +
        formatPrice(price)
    );

    if (side == Side::BUY)
        matchBuy(incoming);
    else
        matchSell(incoming);

    if (incoming.quantity > 0)
        restOrder(incoming);

    return incoming.quantity;
}


// --------------------------------------------------
// MARKET ORDER
// --------------------------------------------------


template <typename TreeNode>
Quantity OrderBookImplementation<TreeNode>::submitMarket(const std::string& user, const std::string& id, Side side, Quantity quantity) {

    if (usedIDs.count(id) || quantity <= 0)
        return -1;

    usedIDs[id] = true;

    Order incoming {
        user,
        id,
        side,
        quantity,
        0
    };

    stats.ordersPlaced++;

    addHistory(
        user,
        "PLACE " + id +
        (side == Side::BUY ? " BUY " : " SELL ") +
        std::to_string(quantity) + " MKT"
    );

    if (side == Side::BUY)
        matchBuy(incoming);
    else
        matchSell(incoming);

    if (incoming.quantity > 0) {
        addHistory(
            user,
            "UNFILLED " + id + " " +
            std::to_string(incoming.quantity)
        );
    }

    return incoming.quantity;
}


// --------------------------------------------------
// CANCEL ORDER
// --------------------------------------------------

template <typename TreeNode>
Quantity OrderBookImplementation<TreeNode>::cancelOrder(const std::string& id) {

    auto found = orderIndex.find(id);

    if (found == orderIndex.end())
        return -1;

    OrderLocation location = found->second;

    std::string user = location.position->user;
    Quantity remaining = location.position->quantity;

    removeOrder(id, location);

    stats.ordersCancelled++;

    addHistory(
        user,
        "CANCEL " + id + " " +
        std::to_string(remaining)
    );

    return remaining;
}


// --------------------------------------------------
// GET BUY BOOK
// --------------------------------------------------

template <typename TreeNode>
std::vector<PriceLevel>
OrderBookImplementation<TreeNode>::getBuyBook(int depth) const {

    std::vector<PriceLevel> result;

    if (depth <= 0)
        return result;

    traverseTree(
        [&](const PriceLevelEntry& level) {

            Quantity total = 0;

            for (const auto& order : *level.orders)
                total += order.quantity;

            result.push_back({
                level.price,
                total,
                static_cast<int>(level.orders->size())
            });

        },
        buyOrders,
        &treeCounters
    );

    std::reverse(result.begin(), result.end());

    if (static_cast<int>(result.size()) > depth)
        result.resize(depth);

    return result;
}


// --------------------------------------------------
// GET SELL BOOK
// --------------------------------------------------

template <typename TreeNode>
std::vector<PriceLevel>
OrderBookImplementation<TreeNode>::getSellBook(int depth) const {

    std::vector<PriceLevel> result;

    if (depth <= 0)
        return result;

    traverseTree(
        [&](const PriceLevelEntry& level) {

            if (static_cast<int>(result.size()) >= depth)
                return;

            Quantity total = 0;

            for (const auto& order : *level.orders)
                total += order.quantity;

            result.push_back({
                level.price,
                total,
                static_cast<int>(level.orders->size())
            });

        },
        sellOrders,
        &treeCounters
    );

    return result;
}


// --------------------------------------------------
// USER HISTORY
// --------------------------------------------------

template <typename TreeNode>
std::vector<HistoryEntry>
OrderBookImplementation<TreeNode>::getHistory(const std::string& user, int n) const {

    std::vector<HistoryEntry> result;

    auto found = userHistory.find(user);

    if (found == userHistory.end())
        return result;

    const auto& history = found->second;

    int start = 0;

    if (n >= 0 && n < static_cast<int>(history.size()))
        start = static_cast<int>(history.size()) - n;

    for (int i = start; i < static_cast<int>(history.size()); i++)
        result.push_back(history[i]);

    return result;
}


// --------------------------------------------------
// TRADE HISTORY
// --------------------------------------------------

template <typename TreeNode>
const HistoryVector<Trade>&
OrderBookImplementation<TreeNode>::getTradeLog() const {
    return tradeLog;
}


// --------------------------------------------------
// STATISTICS
// --------------------------------------------------

template <typename TreeNode>
Statistics
OrderBookImplementation<TreeNode>::getStatistics() const {
    return stats;
}


template <typename TreeNode>
void OrderBookImplementation<TreeNode>::resetStatistics() {
    stats = Statistics{};
    treeCounters.reset();
}


// --------------------------------------------------
// TREE COUNTERS
// --------------------------------------------------

template <typename TreeNode>
TreeCounters
OrderBookImplementation<TreeNode>::getTreeCounters() const {
    return treeCounters;
}

// --------------------------------------------------
// CONTAINER SIZE HELPERS
// --------------------------------------------------

template <typename TreeNode>
int OrderBookImplementation<TreeNode>::getBuyOrderCount() const {
    return static_cast<int>(
        countTree(buyOrders, nullptr)
    );
}


template <typename TreeNode>
int OrderBookImplementation<TreeNode>::getSellOrderCount() const {
    return static_cast<int>(
        countTree(sellOrders, nullptr)
    );
}


template <typename TreeNode>
int OrderBookImplementation<TreeNode>::getRestingOrderCount() const {
    return static_cast<int>(orderIndex.size());
}

OrderBook::OrderBook(Implementation impl) {
    if (impl == Implementation::MAIN) {
        implementation_ =
            std::make_unique<
                OrderBookImplementation<
                    avl_tree::binary_tree_node<PriceLevelEntry>
                >
            >();
    }
    else {
        implementation_ =
            std::make_unique<
                OrderBookImplementation<
                    ::binary_tree_node<PriceLevelEntry>
                >
            >();
    }
}

// --------------------------------------------------
// ORDERBOOK WRAPPER FUNCTIONS
// --------------------------------------------------

void OrderBook::setCommandNumber(long long n) {
    implementation_->setCommandNumber(n);
}

Quantity OrderBook::submitLimit(
    const std::string& user,
    const std::string& id,
    Side side,
    Quantity quantity,
    Price price
) {
    return implementation_->submitLimit(
        user, id, side, quantity, price
    );
}

Quantity OrderBook::submitMarket(
    const std::string& user,
    const std::string& id,
    Side side,
    Quantity quantity
) {
    return implementation_->submitMarket(
        user, id, side, quantity
    );
}

Quantity OrderBook::cancelOrder(const std::string& id) {
    return implementation_->cancelOrder(id);
}

std::vector<PriceLevel> OrderBook::getBuyBook(int depth) const {
    return implementation_->getBuyBook(depth);
}

std::vector<PriceLevel> OrderBook::getSellBook(int depth) const {
    return implementation_->getSellBook(depth);
}

std::vector<HistoryEntry> OrderBook::getHistory(
    const std::string& user,
    int n
) const {
    return implementation_->getHistory(user, n);
}

const HistoryVector<Trade>& OrderBook::getTradeLog() const {
    return implementation_->getTradeLog();
}

Statistics OrderBook::getStatistics() const {
    return implementation_->getStatistics();
}

void OrderBook::resetStatistics() {
    implementation_->resetStatistics();
}

int OrderBook::getBuyOrderCount() const {
    return implementation_->getBuyOrderCount();
}

int OrderBook::getSellOrderCount() const {
    return implementation_->getSellOrderCount();
}

int OrderBook::getRestingOrderCount() const {
    return implementation_->getRestingOrderCount();
}

TreeCounters OrderBook::getTreeCounters() const {
    return implementation_->getTreeCounters();
}

// --------------------------------------------------
// EXPLICIT TEMPLATE INSTANTIATIONS
// --------------------------------------------------

// MAIN: AVL implementation
template class OrderBookImplementation<avl_tree::binary_tree_node<PriceLevelEntry>>;

// ALT: Regular BST implementation
template class OrderBookImplementation<::binary_tree_node<PriceLevelEntry>>;
