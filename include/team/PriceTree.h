#ifndef PRICE_TREE_H
#define PRICE_TREE_H

#include <cstddef>
#include "team/OrderBook.h"
#include "team/TreeCounters.h"

class PriceTree {
public:
    virtual ~PriceTree() = default;

    virtual void insert(const PriceLevelEntry& value) = 0;

    virtual void remove(const PriceLevelEntry& value) = 0;

    virtual PriceLevelEntry* find(Price price) = 0;

    virtual PriceLevelEntry* bestBuy() = 0;

    virtual PriceLevelEntry* bestSell() = 0;

    virtual std::size_t size() const = 0;

    virtual const TreeCounters& getCounters() const = 0;

    virtual void resetCounters() = 0;
};

#endif