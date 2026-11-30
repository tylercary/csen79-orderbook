// dlist.h - doubly linked list, our hand-built replacement for std::list.
// Holds the orders waiting at one price level, oldest first.
// Erase by iterator is O(1), which makes CANCEL fast.
#pragma once

#include <cstddef>
#include <stdexcept>
#include <type_traits>
#include <utility>

#include "kit/counters.h"

namespace team {

template <typename T>
class DList {
    struct Node {
        T value;
        Node* prev;
        Node* next;
    };

public:
    // Iterator over the list. Decrementing end() gives the last element.
    template <bool Const>
    class Iter {
    public:
        using Ref = std::conditional_t<Const, const T&, T&>;
        using Ptr = std::conditional_t<Const, const T*, T*>;

        Iter() = default;
        Ref operator*() const { return node_->value; }
        Ptr operator->() const { return &node_->value; }

        Iter& operator++() {
            KIT_COUNT(counters(), visits);
            node_ = node_->next;
            return *this;
        }
        Iter& operator--() {
            node_ = node_ ? node_->prev : list_->tail_;
            return *this;
        }
        bool operator==(const Iter& o) const { return node_ == o.node_; }
        bool operator!=(const Iter& o) const { return node_ != o.node_; }

        // A plain iterator converts to a const one.
        operator Iter<true>() const { return Iter<true>(node_, list_); }

    private:
        friend class DList;
        Iter(Node* n, const DList* l) : node_(n), list_(l) {}
        Node* node_ = nullptr;
        const DList* list_ = nullptr;
    };

    using iterator = Iter<false>;
    using const_iterator = Iter<true>;

    DList() = default;
    ~DList() { clear(); }

    // Copy: a separate list with the same elements in the same order.
    DList(const DList& o) {
        for (const T& v : o) push_back(v);
    }
    DList& operator=(DList o) {
        swap(o);
        return *this;
    }

    // Move: take the other list's nodes.
    DList(DList&& o) noexcept { swap(o); }

    void swap(DList& o) noexcept {
        std::swap(head_, o.head_);
        std::swap(tail_, o.tail_);
        std::swap(size_, o.size_);
    }

    // Add to the back. O(1). Returns an iterator to the new element.
    iterator push_back(const T& value) {
        Node* n = new Node{value, tail_, nullptr};
        KIT_COUNT(counters(), allocations);
        if (tail_) tail_->next = n;
        else head_ = n;
        tail_ = n;
        ++size_;
        KIT_COUNT(counters(), moves);
        return iterator(n, this);
    }

    // Remove the front element. O(1).
    void pop_front() {
        if (!head_) throw std::out_of_range("pop_front on empty DList");
        erase(begin());
    }

    // Remove the element at it, unlinking it from its neighbors. O(1).
    // Returns an iterator to the next element.
    iterator erase(iterator it) {
        Node* n = it.node_;
        if (!n) throw std::out_of_range("erase end() of DList");
        Node* next = n->next;
        if (n->prev) n->prev->next = n->next;
        else head_ = n->next;
        if (n->next) n->next->prev = n->prev;
        else tail_ = n->prev;
        KIT_COUNT(counters(), moves);
        delete n;
        KIT_COUNT_EXTRA(counters(), "deallocations");
        --size_;
        return iterator(next, this);
    }

    T& front() {
        if (!head_) throw std::out_of_range("front on empty DList");
        return head_->value;
    }
    const T& front() const {
        if (!head_) throw std::out_of_range("front on empty DList");
        return head_->value;
    }
    T& back() {
        if (!tail_) throw std::out_of_range("back on empty DList");
        return tail_->value;
    }

    // Remove everything.
    void clear() {
        while (head_) {
            Node* next = head_->next;
            delete head_;
            head_ = next;
        }
        tail_ = nullptr;
        size_ = 0;
    }

    std::size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }

    iterator begin() { return iterator(head_, this); }
    iterator end() { return iterator(nullptr, this); }
    const_iterator begin() const { return const_iterator(head_, this); }
    const_iterator end() const { return const_iterator(nullptr, this); }

    // Operation counters, shared by every list of this type, because the
    // book keeps one list per price level and we want the total.
    static const kit::Counters& stats() { return counters(); }
    static void reset_stats() { counters().reset(); }

private:
    Node* head_ = nullptr;
    Node* tail_ = nullptr;
    std::size_t size_ = 0;
    static kit::Counters& counters() {
        static kit::Counters c;
        return c;
    }
};

}  // namespace team
