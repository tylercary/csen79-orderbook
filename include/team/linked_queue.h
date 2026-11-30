// linked_queue.h - singly linked queue, the alternative to DList.
// Same interface as DList, but each node only knows the next node.
// Adding at the back and removing from the front are O(1), but erasing
// from the middle (a CANCEL) must walk from the front to find the
// previous node, so it costs O(k) for k orders at that price.
#pragma once

#include <cstddef>
#include <stdexcept>
#include <type_traits>
#include <utility>

#include "kit/counters.h"

namespace team {

template <typename T>
class LinkedQueue {
    struct Node {
        T value;
        Node* next;
    };

public:
    // Forward iterator. Decrementing end() gives the last element
    // (the only step backward a singly linked list can do cheaply).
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
            if (node_) throw std::logic_error("LinkedQueue can only step back from end()");
            node_ = list_->tail_;
            return *this;
        }
        bool operator==(const Iter& o) const { return node_ == o.node_; }
        bool operator!=(const Iter& o) const { return node_ != o.node_; }

        operator Iter<true>() const { return Iter<true>(node_, list_); }

    private:
        friend class LinkedQueue;
        Iter(Node* n, const LinkedQueue* l) : node_(n), list_(l) {}
        Node* node_ = nullptr;
        const LinkedQueue* list_ = nullptr;
    };

    using iterator = Iter<false>;
    using const_iterator = Iter<true>;

    LinkedQueue() = default;
    ~LinkedQueue() { clear(); }

    LinkedQueue(const LinkedQueue& o) {
        for (const T& v : o) push_back(v);
    }
    LinkedQueue& operator=(LinkedQueue o) {
        swap(o);
        return *this;
    }
    LinkedQueue(LinkedQueue&& o) noexcept { swap(o); }

    void swap(LinkedQueue& o) noexcept {
        std::swap(head_, o.head_);
        std::swap(tail_, o.tail_);
        std::swap(size_, o.size_);
    }

    // Add to the back. O(1). Returns an iterator to the new element.
    iterator push_back(const T& value) {
        Node* n = new Node{value, nullptr};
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
        if (!head_) throw std::out_of_range("pop_front on empty LinkedQueue");
        erase(begin());
    }

    // Remove the element at it. O(1) at the front, otherwise O(k):
    // walks from the front to find the node before it.
    iterator erase(iterator it) {
        Node* n = it.node_;
        if (!n) throw std::out_of_range("erase end() of LinkedQueue");
        Node* next = n->next;
        Node* prev = nullptr;
        if (n == head_) {
            head_ = next;
        } else {
            prev = head_;
            KIT_COUNT(counters(), visits);
            while (prev->next != n) {
                KIT_COUNT(counters(), comparisons);
                prev = prev->next;
                KIT_COUNT(counters(), visits);
            }
            prev->next = next;
        }
        if (n == tail_) tail_ = prev;  // prev is nullptr when n was the only node
        KIT_COUNT(counters(), moves);
        delete n;
        KIT_COUNT_EXTRA(counters(), "deallocations");
        --size_;
        return iterator(next, this);
    }

    T& front() {
        if (!head_) throw std::out_of_range("front on empty LinkedQueue");
        return head_->value;
    }
    const T& front() const {
        if (!head_) throw std::out_of_range("front on empty LinkedQueue");
        return head_->value;
    }
    T& back() {
        if (!tail_) throw std::out_of_range("back on empty LinkedQueue");
        return tail_->value;
    }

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

    // Operation counters, shared by every queue of this type (see DList).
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
