#ifndef AVL_TREE_H
#define AVL_TREE_H

#include <algorithm>
#include <iostream>
#include <iomanip>
#include <cstddef>

template <class Item>
class binary_tree_node {
public:
    using value_type = Item;

    explicit binary_tree_node(
        const Item& init_data = Item(),
        binary_tree_node* init_left = NULL,
        binary_tree_node* init_right = NULL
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
        return left_field == NULL &&
               right_field == NULL;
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
    return node == NULL ? 0 : node->height();
}


// Get balance factor
template <class Item>
int get_balance(binary_tree_node<Item>* node) {
    if (node == NULL)
        return 0;

    return get_height(node->left()) -
           get_height(node->right());
}


// Update node height
template <class Item>
void update_height(binary_tree_node<Item>* node) {
    if (node != NULL) {
        node->set_height(1 + std::max(get_height(node->left()), get_height(node->right())));
    }
}


// Right rotation (LL case)
template <class Item>
binary_tree_node<Item>* rotate_right(binary_tree_node<Item>* y) {
    binary_tree_node<Item>* x = y->left();
    binary_tree_node<Item>* T2 = x->right();

    x->right() = y;
    y->left() = T2;

    update_height(y);
    update_height(x);

    return x;
}


// Left rotation (RR case)
template <class Item>
binary_tree_node<Item>* rotate_left(binary_tree_node<Item>* x) {
    binary_tree_node<Item>* y = x->right();
    binary_tree_node<Item>* T2 = y->left();

    y->left() = x;
    x->right() = T2;

    update_height(x);
    update_height(y);

    return y;
}


// Balance the tree
template <class Item>
binary_tree_node<Item>* rebalance(binary_tree_node<Item>* node) {
    if (node == NULL) {
        return NULL;
    }

    update_height(node);

    int balance = get_balance(node);

    // Left heavy
    if (balance > 1) {

        // LR case
        if (get_balance(node->left()) < 0) {
            node->left() = rotate_left(node->left());
        }

        // LL case
        return rotate_right(node);
    }

    // Right heavy
    if (balance < -1) {

        // RL case
        if (get_balance(node->right()) > 0) {
            node->right() = rotate_right(node->right());
        }

        // RR case
        return rotate_left(node);
    }

    return node;
}


// AVL insertion
template <class Item>
binary_tree_node<Item>* avl_insert(binary_tree_node<Item>* root,
    const Item& value
) {
    if (root == NULL) {
        return new binary_tree_node<Item>(value);
    }

    if (value < root->data()) {
        root->left() = avl_insert(root->left(), value);
    }
    else if (value > root->data()) {
        root->right() = avl_insert(root->right(), value);
    }
    else {
        return root; // Ignore duplicates
    }

    return rebalance(root);
}


// Find minimum node
template <class Item>
binary_tree_node<Item>* find_min(
    binary_tree_node<Item>* node
) {
    while (node->left() != NULL) {
        node = node->left();
    }

    return node;
}


// AVL deletion
template <class Item>
binary_tree_node<Item>* avl_remove(binary_tree_node<Item>* root, const Item& value) {
    if (root == NULL)
        return NULL;

    if (value < root->data()) {
        root->left() = avl_remove(root->left(), value);
    } else if (value > root->data()) {
        root->right() = avl_remove(root->right(), value);
    } else {

        // Zero or one child
        if (root->left() == NULL || root->right() == NULL) {
            binary_tree_node<Item>* child = root->left() != NULL ? root->left(): root->right();
            delete root;
            return child;
        }

        // Two children
        binary_tree_node<Item>* successor = find_min(root->right());

        root->set_data(successor->data());

        root->right() = avl_remove(root->right(), successor->data());
    }

    return rebalance(root);
}


// Tree traversal functions
template <class Process, class BTNode>
void inorder(Process f, BTNode* node_ptr) {
    if (node_ptr != NULL) {
        inorder(f, node_ptr->left());
        f(node_ptr->data());
        inorder(f, node_ptr->right());
    }
}

template <class Process, class BTNode>
void preorder(Process f, BTNode* node_ptr) {
    if (node_ptr != NULL) {
        f(node_ptr->data());
        preorder(f, node_ptr->left());
        preorder(f, node_ptr->right());
    }
}

template <class Process, class BTNode>
void postorder(Process f, BTNode* node_ptr) {
    if (node_ptr != NULL) {
        postorder(f, node_ptr->left());
        postorder(f, node_ptr->right());
        f(node_ptr->data());
    }
}


// Print tree
template <class Item, class SizeType>
void print(const binary_tree_node<Item>* node_ptr, SizeType depth) {
    if (node_ptr != NULL) {
        print(node_ptr->right(), depth + 1);

        std::cout << std::setw(4 * static_cast<int>(depth)) << "" << node_ptr->data() << '\n';

        print(node_ptr->left(), depth + 1);
    }
}


// Clear tree
template <class Item>
void tree_clear(binary_tree_node<Item>*& root_ptr) {
    if (root_ptr != NULL) {
        tree_clear(root_ptr->left());
        tree_clear(root_ptr->right());

        delete root_ptr;
        root_ptr = NULL;
    }
}


// Copy tree
template <class Item>
binary_tree_node<Item>* tree_copy(
    const binary_tree_node<Item>* root_ptr
) {
    if (root_ptr == NULL)
        return NULL;

    auto* left_copy = tree_copy(root_ptr->left());
    auto* right_copy = tree_copy(root_ptr->right());

    auto* copy = new binary_tree_node<Item>(root_ptr->data(), left_copy, right_copy);

    copy->set_height(root_ptr->height());

    return copy;
}


// Tree size
template <class Item>
std::size_t tree_size(const binary_tree_node<Item>* node_ptr) {
    if (node_ptr == NULL) return 0;

    return 1 + tree_size(node_ptr->left()) + tree_size(node_ptr->right());
}

#endif // AVL_TREE_H