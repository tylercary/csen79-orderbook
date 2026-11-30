#ifndef AVL_TREE_H
#define AVL_TREE_H

#include <algorithm>
#include <iostream>
#include <iomanip>
#include <cstddef>
#include "TreeCounters.h"

namespace avl_tree {

template <class Item>
class binary_tree_node {
public:
    using value_type = Item;

    explicit binary_tree_node(
        const Item& init_data = Item(),
        binary_tree_node* init_left = nullptr,
        binary_tree_node* init_right = nullptr
    )
        : data_field(init_data),
          left_field(init_left),
          right_field(init_right),
          height_field(1) {}

    Item& data() { return data_field; }

    binary_tree_node*& left() { return left_field; }
    binary_tree_node*& right() { return right_field; }

    void set_data(const Item& new_data) {
        data_field = new_data;
    }

    void set_left(binary_tree_node* new_left) {
        left_field = new_left;
    }

    void set_right(binary_tree_node* new_right) {
        right_field = new_right;
    }

    const Item& data() const { return data_field; }

    const binary_tree_node* left() const {
        return left_field;
    }

    const binary_tree_node* right() const {
        return right_field;
    }

    int height() const {
        return height_field;
    }

    void set_height(int h) {
        height_field = h;
    }

    bool is_leaf() const {
        return left_field == nullptr &&
               right_field == nullptr;
    }

private:
    Item data_field;
    binary_tree_node* left_field;
    binary_tree_node* right_field;
    int height_field;
};


// Get node height
template <class Item>
int get_height(binary_tree_node<Item>* node) {
    return node == nullptr ? 0 : node->height();
}


// Get balance factor
template <class Item>
int get_balance(binary_tree_node<Item>* node) {
    if (node == nullptr)
        return 0;

    return get_height(node->left()) -
           get_height(node->right());
}


// Update node height
template <class Item>
void update_height(binary_tree_node<Item>* node) {
    if (node != nullptr) {
        node->set_height(
            1 + std::max(
                get_height(node->left()),
                get_height(node->right())
            )
        );
    }
}


// Right rotation (LL case)
template <class Item>
binary_tree_node<Item>* rotate_right(binary_tree_node<Item>* y, TreeCounters* counters = nullptr) {
    binary_tree_node<Item>* x = y->left();
    binary_tree_node<Item>* T2 = x->right();

    x->right() = y;
    y->left() = T2;

    update_height(y);
    update_height(x);

    if (counters) counters->rotations++;

    return x;
}


// Left rotation (RR case)
template <class Item>
binary_tree_node<Item>* rotate_left(binary_tree_node<Item>* x, TreeCounters* counters = nullptr) {
    binary_tree_node<Item>* y = x->right();
    binary_tree_node<Item>* T2 = y->left();

    y->left() = x;
    x->right() = T2;

    update_height(x);
    update_height(y);

    if (counters) counters->rotations++;

    return y;
}


// Balance the tree
template <class Item>
binary_tree_node<Item>* rebalance(binary_tree_node<Item>* node, TreeCounters* counters = nullptr) {
    if (node == nullptr)
        return nullptr;

    update_height(node);

    int balance = get_balance(node);

    // Left heavy
    if (balance > 1) {

        // LR case
        if (get_balance(node->left()) < 0) {
            node->left() = rotate_left(node->left(), counters);
        }

        // LL case
        return rotate_right(node, counters);
    }

    // Right heavy
    if (balance < -1) {

        // RL case
        if (get_balance(node->right()) > 0) {
            node->right() = rotate_right(node->right(), counters);
        }

        // RR case
        return rotate_left(node, counters);
    }

    return node;
}


// AVL insertion
template <class Item>
binary_tree_node<Item>* avl_insert(
    binary_tree_node<Item>* root,
    const Item& value,
    TreeCounters* counters = nullptr
) {
    if (root == nullptr) {
        auto* node = new binary_tree_node<Item>(value);

        if (counters) counters->allocations++;

        return node;
    }

    if (counters) {
        counters->comparisons++;
        counters->elementsVisited++;
    }

    if (value < root->data()) {
        root->left() = avl_insert(root->left(), value, counters);
    } else {
        if (counters) counters->comparisons++;

        if (value > root->data()) {
            root->right() = avl_insert(root->right(), value, counters);
        } else {
            return root;
        }
    }

    return rebalance(root, counters);
}


// Find minimum node
template <class Item>
binary_tree_node<Item>* find_min(binary_tree_node<Item>* node, TreeCounters* counters = nullptr) {
    if (node == nullptr)
        return nullptr;

    while (node->left() != nullptr) {
        if (counters) {
            counters->elementsVisited++;
        }

        node = node->left();
    }

    return node;
}


// AVL deletion
template <class Item>
binary_tree_node<Item>* avl_remove(
    binary_tree_node<Item>* root,
    const Item& value,
    TreeCounters* counters = nullptr
) {
    if (root == nullptr)
        return nullptr;

    if (counters) {
        counters->comparisons++;
        counters->elementsVisited++;
    }

    if (value < root->data()) {
        root->left() = avl_remove(root->left(), value, counters);
    } else {
        if (counters) counters->comparisons++;

        if (value > root->data()) {
            root->right() = avl_remove(root->right(), value, counters);
        } else {

            // Zero or one child
            if (root->left() == nullptr || root->right() == nullptr) {
                binary_tree_node<Item>* child =
                    root->left() != nullptr
                    ? root->left()
                    : root->right();

                if (counters) counters->deallocations++;

                delete root;
                return child;
            }

            // Two children
            binary_tree_node<Item>* successor =
                find_min(root->right(), counters);

            root->set_data(successor->data());

            root->right() = avl_remove(
                root->right(),
                successor->data(),
                counters
            );
        }
    }

    return rebalance(root, counters);
}


// Tree traversal functions
template <class Process, class BTNode>
void inorder(
    Process f,
    BTNode* node_ptr,
    TreeCounters* counters = nullptr
) {
    if (node_ptr != nullptr) {
        avl_tree::inorder(f, node_ptr->left(), counters);

        if (counters) counters->elementsVisited++;

        f(node_ptr->data());

        avl_tree::inorder(f, node_ptr->right(), counters);
    }
}

template <class Process, class BTNode>
void preorder(
    Process f,
    BTNode* node_ptr,
    TreeCounters* counters = nullptr
) {
    if (node_ptr != nullptr) {
        if (counters) counters->elementsVisited++;

        f(node_ptr->data());

        avl_tree::preorder(f, node_ptr->left(), counters);
        avl_tree::preorder(f, node_ptr->right(), counters);
    }
}

template <class Process, class BTNode>
void postorder(
    Process f,
    BTNode* node_ptr,
    TreeCounters* counters = nullptr
) {
    if (node_ptr != nullptr) {
        avl_tree::postorder(f, node_ptr->left(), counters);
        avl_tree::postorder(f, node_ptr->right(), counters);

        if (counters) counters->elementsVisited++;

        f(node_ptr->data());
    }
}


// Print tree
template <class Item, class SizeType>
void print(
    const binary_tree_node<Item>* node_ptr,
    SizeType depth
) {
    if (node_ptr != nullptr) {
        print(node_ptr->right(), depth + 1);

        std::cout << std::setw(4 * static_cast<int>(depth))
                  << "" << node_ptr->data() << '\n';

        print(node_ptr->left(), depth + 1);
    }
}


// Clear tree
template <class Item>
void tree_clear(
    binary_tree_node<Item>*& root_ptr,
    TreeCounters* counters = nullptr
) {
    if (root_ptr != nullptr) {
        tree_clear(root_ptr->left(), counters);
        tree_clear(root_ptr->right(), counters);

        if (counters) counters->deallocations++;

        delete root_ptr;
        root_ptr = nullptr;
    }
}


// Copy tree
template <class Item>
binary_tree_node<Item>* tree_copy(
    const binary_tree_node<Item>* root_ptr,
    TreeCounters* counters = nullptr
) {
    if (root_ptr == nullptr)
        return nullptr;

    auto* left_copy = tree_copy(root_ptr->left(), counters);
    auto* right_copy = tree_copy(root_ptr->right(), counters);

    auto* copy = new binary_tree_node<Item>(
        root_ptr->data(),
        left_copy,
        right_copy
    );

    copy->set_height(root_ptr->height());

    if (counters) counters->allocations++;

    return copy;
}


// Tree size
template <class Item>
std::size_t tree_size(
    const binary_tree_node<Item>* node_ptr,
    TreeCounters* counters = nullptr
) {
    if (node_ptr == nullptr)
        return 0;

    if (counters) counters->elementsVisited++;

    return 1 +
        tree_size(node_ptr->left(), counters) +
        tree_size(node_ptr->right(), counters);
}

} // namespace avl_tree

#endif // AVL_TREE_H
