// Unit tests for team::DList and team::LinkedQueue.
// Both share one interface, so every test runs on both.
#include "doctest/doctest.h"
#include "team/dlist.h"
#include "team/linked_queue.h"

#include <string>
#include <vector>

using team::DList;
using team::LinkedQueue;

// Copies the list into a vector, front to back.
template <typename L>
std::vector<int> items(const L& l) {
    std::vector<int> v;
    for (int x : l) v.push_back(x);
    return v;
}

// Empty list: size 0, and bad access throws instead of crashing.
TEST_CASE_TEMPLATE("order list: empty", L, DList<int>, LinkedQueue<int>) {
    L l;
    CHECK(l.empty());
    CHECK(l.size() == 0);
    CHECK(l.begin() == l.end());
    CHECK_THROWS(l.front());
    CHECK_THROWS(l.pop_front());
}

// One element: add it, read it, remove it (removing the only element).
TEST_CASE_TEMPLATE("order list: one element", L, DList<int>, LinkedQueue<int>) {
    L l;
    auto it = l.push_back(7);
    CHECK(*it == 7);
    CHECK(l.front() == 7);
    CHECK(l.back() == 7);
    l.erase(it);
    CHECK(l.empty());
    CHECK(l.begin() == l.end());
    l.push_back(8);  // still usable after becoming empty
    CHECK(items(l) == std::vector<int>{8});
}

// Oldest first: elements come out in the order they were added.
TEST_CASE_TEMPLATE("order list: FIFO order", L, DList<int>, LinkedQueue<int>) {
    L l;
    for (int i = 1; i <= 5; ++i) l.push_back(i);
    CHECK(items(l) == std::vector<int>{1, 2, 3, 4, 5});
    l.pop_front();
    CHECK(l.front() == 2);
    CHECK(l.size() == 4);
}

// Duplicates are all kept.
TEST_CASE_TEMPLATE("order list: duplicates", L, DList<int>, LinkedQueue<int>) {
    L l;
    l.push_back(5);
    l.push_back(5);
    l.push_back(5);
    CHECK(l.size() == 3);
    CHECK(items(l) == std::vector<int>{5, 5, 5});
}

// Removing the first, a middle, and the last element (what CANCEL does).
TEST_CASE_TEMPLATE("order list: erase first, middle, last", L, DList<int>, LinkedQueue<int>) {
    L l;
    auto a = l.push_back(1);
    l.push_back(2);
    auto c = l.push_back(3);
    l.push_back(4);
    auto e = l.push_back(5);

    l.erase(c);  // middle
    CHECK(items(l) == std::vector<int>{1, 2, 4, 5});
    l.erase(a);  // first
    CHECK(items(l) == std::vector<int>{2, 4, 5});
    CHECK(l.front() == 2);
    l.erase(e);  // last
    CHECK(items(l) == std::vector<int>{2, 4});
    CHECK(l.back() == 4);
    l.push_back(6);  // tail is still correct after removing the last element
    CHECK(items(l) == std::vector<int>{2, 4, 6});
}

// Stepping back from end() gives the last element (OrderBook uses this).
TEST_CASE_TEMPLATE("order list: --end() is the last element", L, DList<int>, LinkedQueue<int>) {
    L l;
    l.push_back(1);
    l.push_back(2);
    auto it = l.end();
    --it;
    CHECK(*it == 2);
}

// Changing a copy leaves the original alone.
TEST_CASE_TEMPLATE("order list: copy is independent", L, DList<int>, LinkedQueue<int>) {
    L a;
    a.push_back(1);
    L b = a;
    b.push_back(2);
    CHECK(items(a) == std::vector<int>{1});
    CHECK(items(b) == std::vector<int>{1, 2});
}

// Works with a struct, through -> and modifying through the iterator.
TEST_CASE_TEMPLATE("order list: struct elements", L, DList<std::string>, LinkedQueue<std::string>) {
    L l;
    auto it = l.push_back("abc");
    CHECK(it->size() == 3);
    *it = "xy";
    CHECK(l.front() == "xy");
}

// The difference the benchmarks measure: erasing the last of k elements.
TEST_CASE("order list: DList erase is O(1), LinkedQueue erase walks") {
    DList<int> d;
    LinkedQueue<int> q;
    for (int i = 0; i < 100; ++i) {
        d.push_back(i);
        q.push_back(i);
    }
    auto dl = d.end();
    --dl;
    auto ql = q.end();
    --ql;
    d.reset_stats();
    q.reset_stats();
    d.erase(dl);
    q.erase(ql);
    CHECK(d.stats().visits == 0);   // just unlinks the node
    CHECK(q.stats().visits >= 99);  // walks from the front to find the previous node
}

// Counters (shared by all lists of one type): one allocation per element,
// one deallocation per erase.
TEST_CASE_TEMPLATE("order list: counters", L, DList<int>, LinkedQueue<int>) {
    L l;
    L::reset_stats();  // counters are shared by all lists of this type
    auto it = l.push_back(1);
    l.push_back(2);
    CHECK(l.stats().allocations == 2);
    l.erase(it);
    CHECK(l.stats().extra.at("deallocations") == 1);
    l.reset_stats();
    CHECK(l.stats().allocations == 0);
}
