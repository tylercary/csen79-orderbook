// dyn_array.h - growable array, our hand-built replacement for std::vector.
// Used for the trade log and each user's HISTORY.
#pragma once

#include <cstddef>
#include <stdexcept>
#include <utility>

#include "kit/counters.h"

namespace team {

template <typename T>
class DynArray {
public:
    DynArray() = default;

    // Free the array so nothing leaks.
    ~DynArray() { delete[] data_; }

    // Copy: make a separate array with the same elements.
    DynArray(const DynArray& o) : data_(nullptr), size_(0), cap_(0) {
        if (o.size_ > 0) {
            data_ = new T[o.size_];
            KIT_COUNT(stats_, allocations);
            cap_ = o.size_;
            for (std::size_t i = 0; i < o.size_; ++i) data_[i] = o.data_[i];
            size_ = o.size_;
            KIT_COUNT_N(stats_, moves, o.size_);
        }
    }

    // Assignment: copy into o, then swap with it (copy-and-swap).
    DynArray& operator=(DynArray o) {
        swap(o);
        return *this;
    }

    // Move: take the other array's memory instead of copying it.
    DynArray(DynArray&& o) noexcept { swap(o); }

    // Exchange contents with another array.
    void swap(DynArray& o) noexcept {
        std::swap(data_, o.data_);
        std::swap(size_, o.size_);
        std::swap(cap_, o.cap_);
        std::swap(stats_, o.stats_);
    }

    // Add to the end, growing first if full. O(1) amortized.
    void push_back(const T& value) {
        if (size_ == cap_) grow();
        data_[size_++] = value;
    }

    void push_back(T&& value) {
        if (size_ == cap_) grow();
        data_[size_++] = std::move(value);
    }

    // Remove the last element.
    void pop_back() {
        if (size_ == 0) throw std::out_of_range("pop_back on empty DynArray");
        --size_;
    }

    // Access by index, no bounds check. O(1).
    T& operator[](std::size_t i) {
        KIT_COUNT(stats_, visits);
        return data_[i];
    }
    const T& operator[](std::size_t i) const {
        KIT_COUNT(stats_, visits);
        return data_[i];
    }

    // Access by index with a bounds check.
    T& at(std::size_t i) {
        if (i >= size_) throw std::out_of_range("DynArray index");
        return (*this)[i];
    }

    // Last element.
    T& back() {
        if (size_ == 0) throw std::out_of_range("back on empty DynArray");
        return data_[size_ - 1];
    }

    std::size_t size() const { return size_; }      // elements stored
    std::size_t capacity() const { return cap_; }   // room before next grow
    bool empty() const { return size_ == 0; }
    void clear() { size_ = 0; }                     // keeps the memory

    // Pointers for range-for loops.
    T* begin() { return data_; }
    T* end() { return data_ + size_; }
    const T* begin() const { return data_; }
    const T* end() const { return data_ + size_; }

    // Operation counters for STATS and benchmarks.
    const kit::Counters& stats() const { return stats_; }
    void reset_stats() { stats_.reset(); }

private:
    // Double the capacity (start at 4) and move elements to the new array.
    void grow() {
        std::size_t new_cap = cap_ == 0 ? 4 : cap_ * 2;
        T* bigger = new T[new_cap];
        KIT_COUNT(stats_, allocations);
        KIT_COUNT_EXTRA(stats_, "resizes");
        for (std::size_t i = 0; i < size_; ++i) bigger[i] = std::move(data_[i]);
        KIT_COUNT_N(stats_, moves, size_);
        delete[] data_;
        data_ = bigger;
        cap_ = new_cap;
    }

    T* data_ = nullptr;     // heap array
    std::size_t size_ = 0;  // elements in use
    std::size_t cap_ = 0;   // allocated slots
    mutable kit::Counters stats_;  // mutable so const reads can count visits
};

}  // namespace team
