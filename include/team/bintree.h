#ifndef BINTREE_H
#define BINTREE_H

#include <cassert>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <vector>
#include "TreeCounters.h"


template <class Item>
class binary_tree_node {
public:
    using value_type = Item;

    explicit binary_tree_node(
        const Item& init_data = Item(),
        binary_tree_node* init_left = nullptr,
        binary_tree_node* init_right = nullptr
    )
        : data_field(init_data), left_field(init_left), right_field(init_right) {}

    Item& data() { return data_field; }
    binary_tree_node*& left() { return left_field; }
    binary_tree_node*& right() { return right_field; }

    void set_data(const Item& new_data) { data_field = new_data; }
    void set_left(binary_tree_node* new_left) { left_field = new_left; }
    void set_right(binary_tree_node* new_right) { right_field = new_right; }

    const Item& data() const { return data_field; }
    const binary_tree_node* left() const { return left_field; }
    const binary_tree_node* right() const { return right_field; }

    bool is_leaf() const {
        return (left_field == nullptr) && (right_field == nullptr);
    }

private:
    Item data_field;
    binary_tree_node* left_field;
    binary_tree_node* right_field;
};


// --------------------------------------------------
// BST INSERTION
// --------------------------------------------------

template <class Item>
binary_tree_node<Item>* bst_insert(binary_tree_node<Item>* root, const Item& value, TreeCounters* counters = nullptr) {
    if (root == nullptr) {
        if (counters) counters->allocations++;
        return new binary_tree_node<Item>(value);
    }

    if (counters) {
        counters->elementsVisited++;
        counters->comparisons++;
    }

    if (value < root->data()) {
        root->left() = bst_insert(root->left(), value, counters);
    } else {
        if (counters) counters->comparisons++;

        if (value > root->data()) {
            root->right() = bst_insert(root->right(), value, counters);
        }
    }

    // Ignore duplicates.
    return root;
}


// --------------------------------------------------
// BST SEARCH
// --------------------------------------------------

template <class Item>
binary_tree_node<Item>* bst_search(binary_tree_node<Item>* root, const Item& value, TreeCounters* counters = nullptr) {
    while (root != nullptr) {

        if (counters) {
            counters->elementsVisited++;
            counters->comparisons++;
        }

        if (value < root->data()) {
            root = root->left();
        } else {
            if (counters) counters->comparisons++;

            if (value > root->data()) {
                root = root->right();
            } else {
                return root;
            }
        }
    }

    return nullptr;
}


// --------------------------------------------------
// FIND MINIMUM
// --------------------------------------------------

template <class Item>
binary_tree_node<Item>* bst_find_min(binary_tree_node<Item>* node, TreeCounters* counters = nullptr) {
    if (node == nullptr) {
        return nullptr;
    }

    while (node->left() != nullptr) {
        if (counters) {
            counters->elementsVisited++;
            counters->comparisons++;
        }

        node = node->left();
    }

    return node;
}


template <class Item>
binary_tree_node<Item>* bst_remove(binary_tree_node<Item>* root, const Item& value, TreeCounters* counters = nullptr) {
    if (root == nullptr) {
        return nullptr;
    }

    if (counters) {
        counters->elementsVisited++;
        counters->comparisons++;
    }

    if (value < root->data()) {
        root->left() = bst_remove(root->left(), value, counters);
    }
    else {
        if (counters) counters->comparisons++;

        if (value > root->data()) {
            root->right() = bst_remove(root->right(), value, counters);
        }
        else {

            // Case 1: No left child.
            if (root->left() == nullptr) {
                auto* temp = root->right();

                if (counters) counters->deallocations++;

                delete root;
                return temp;
            }

            // Case 2: No right child.
            if (root->right() == nullptr) {
                auto* temp = root->left();

                if (counters) counters->deallocations++;

                delete root;
                return temp;
            }

            auto* successor = bst_find_min(root->right(), counters);
            root->set_data(successor->data());
            root->right() = bst_remove(
                root->right(),
                successor->data(),
                counters
            );
        }
    }

    return root;
}

template <class Process, class BTNode>
void inorder(Process f, BTNode* node_ptr, TreeCounters* counters = nullptr) {
    if (node_ptr != nullptr) {
        inorder(f, node_ptr->left(), counters);
        if (counters) counters->elementsVisited++;
        f(node_ptr->data());
        inorder(f, node_ptr->right(), counters);
    }
}

template <class Process, class BTNode>
void preorder(Process f, BTNode* node_ptr, TreeCounters* counters = nullptr) {
    if (node_ptr != nullptr) {
        if (counters) counters->elementsVisited++;
        f(node_ptr->data());
        preorder(f, node_ptr->left(), counters);
        preorder(f, node_ptr->right(), counters);
    }
}

template <class Process, class BTNode>
void postorder(Process f, BTNode* node_ptr, TreeCounters* counters = nullptr) {
    if (node_ptr != nullptr) {
        postorder(f, node_ptr->left(), counters);
        postorder(f, node_ptr->right(), counters);
        if (counters) counters->elementsVisited++;
        f(node_ptr->data());
    }
}

template <class Item, class SizeType>
void print(const binary_tree_node<Item>* node_ptr, SizeType depth) {
    if (node_ptr != nullptr) {
        print(node_ptr->right(), depth + 1);
        std::cout << std::setw(4 * static_cast<int>(depth)) << "" << node_ptr->data() << '\n';
        print(node_ptr->left(), depth + 1);
    }
}

template <class Item>
void tree_clear(binary_tree_node<Item>*& root_ptr, TreeCounters* counters = nullptr) {
    if (root_ptr != nullptr) {
        tree_clear(root_ptr->left(), counters);
        tree_clear(root_ptr->right(), counters);

        if (counters) counters->deallocations++;

        delete root_ptr;
        root_ptr = nullptr;
    }
}

template <class Item>
binary_tree_node<Item>* tree_copy(const binary_tree_node<Item>* root_ptr, TreeCounters* counters = nullptr) {
    if (root_ptr == nullptr) {
        return nullptr;
    }
    auto* left_copy = tree_copy(root_ptr->left(), counters);
    auto* right_copy = tree_copy(root_ptr->right(), counters);

    if (counters) counters->allocations++;

    return new binary_tree_node<Item>(root_ptr->data(), left_copy, right_copy);
}

template <class Item>
std::size_t tree_size(const binary_tree_node<Item>* node_ptr, TreeCounters* counters = nullptr) {
    if (node_ptr == nullptr) {
        return 0;
    }

    if (counters) counters->elementsVisited++;

    return 1 + tree_size(node_ptr->left(), counters) + tree_size(node_ptr->right(), counters);
}

#endif
