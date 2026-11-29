// Unit tests for team::DynArray.
#include "doctest/doctest.h"
#include "team/dyn_array.h"

#include <string>

using team::DynArray;

// Empty array: size 0, and bad access throws instead of crashing.
TEST_CASE("DynArray: empty") {
    DynArray<int> a;
    CHECK(a.size() == 0);
    CHECK(a.empty());
    CHECK(a.capacity() == 0);
    CHECK_THROWS(a.pop_back());
    CHECK_THROWS(a.back());
    CHECK_THROWS(a.at(0));
}

// Add one, read it, remove it.
TEST_CASE("DynArray: one element") {
    DynArray<int> a;
    a.push_back(7);
    CHECK(a.size() == 1);
    CHECK(a[0] == 7);
    CHECK(a.back() == 7);
    a.pop_back();
    CHECK(a.empty());
}

// Order survives many resizes.
TEST_CASE("DynArray: many pushes keep order across resizes") {
    DynArray<int> a;
    for (int i = 0; i < 1000; ++i) a.push_back(i);
    CHECK(a.size() == 1000);
    for (int i = 0; i < 1000; ++i) CHECK(a[i] == i);
    CHECK(a.capacity() >= 1000);
}

// Identical values are all kept.
TEST_CASE("DynArray: duplicates are kept") {
    DynArray<int> a;
    a.push_back(5);
    a.push_back(5);
    a.push_back(5);
    CHECK(a.size() == 3);
    for (int x : a) CHECK(x == 5);
}

// Reading the last n entries, like HISTORY <user> n.
TEST_CASE("DynArray: last n entries (HISTORY <user> n)") {
    DynArray<std::string> a;
    for (int i = 0; i < 10; ++i) a.push_back("e" + std::to_string(i));
    std::size_t n = 3, start = a.size() - n;
    CHECK(a[start] == "e7");
    CHECK(a[start + 2] == "e9");
}

// Changing a copy leaves the original alone.
TEST_CASE("DynArray: copy is independent") {
    DynArray<int> a;
    a.push_back(1);
    DynArray<int> b = a;
    b.push_back(2);
    CHECK(a.size() == 1);
    CHECK(b.size() == 2);
}

// Counters match the expected number of resizes.
TEST_CASE("DynArray: counters track resizes") {
    DynArray<int> a;
    for (int i = 0; i < 100; ++i) a.push_back(i);
    // capacity 4 -> 8 -> 16 -> 32 -> 64 -> 128 = 6 allocations
    CHECK(a.stats().allocations == 6);
    CHECK(a.stats().extra.at("resizes") == 6);
    a.reset_stats();
    CHECK(a.stats().allocations == 0);
}
