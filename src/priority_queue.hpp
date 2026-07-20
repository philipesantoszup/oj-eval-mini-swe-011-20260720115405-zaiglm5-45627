#ifndef SJTU_PRIORITY_QUEUE_HPP
#define SJTU_PRIORITY_QUEUE_HPP

#include <cstddef>
#include <functional>
#include "exceptions.hpp"

namespace sjtu {

template<typename T, class Compare = std::less<T>>
class priority_queue {
private:
    struct Node {
        T data;
        Node* left;
        Node* right;
        int npl; // null path length for leftist heap
        
        Node(const T& e) : data(e), left(nullptr), right(nullptr), npl(1) {}
        Node(const Node& other) : data(other.data), left(nullptr), right(nullptr), npl(other.npl) {
            if (other.left) left = new Node(*other.left);
            if (other.right) right = new Node(*other.right);
        }
    };
    
    Node* root;
    size_t heap_size;
    Compare cmp;
    
    // Deep copy a tree
    Node* copy_tree(Node* node) {
        if (!node) return nullptr;
        Node* new_node = new Node(node->data);
        new_node->npl = node->npl;
        new_node->left = copy_tree(node->left);
        new_node->right = copy_tree(node->right);
        return new_node;
    }
    
    // Delete a tree
    void delete_tree(Node* node) {
        if (node) {
            delete_tree(node->left);
            delete_tree(node->right);
            delete node;
        }
    }
    
    // Merge two leftist heaps (returns new root)
    // Note: This function may throw exceptions from Compare
    Node* merge_trees(Node* a, Node* b) {
        if (!a) return b;
        if (!b) return a;
        
        try {
            // Ensure a has the larger root (max-heap property)
            if (cmp(a->data, b->data)) {
                // b's root is larger, swap
                Node* temp = a;
                a = b;
                b = temp;
            }
            
            // Merge b with a's right subtree
            Node* merged_right = merge_trees(a->right, b);
            a->right = merged_right;
            
            // Maintain leftist property: left subtree's npl >= right subtree's npl
            if (!a->left || (a->right && a->left->npl < a->right->npl)) {
                Node* temp = a->left;
                a->left = a->right;
                a->right = temp;
            }
            
            // Update npl
            if (a->right) {
                a->npl = std::min(a->left ? a->left->npl : 0, a->right->npl) + 1;
            } else {
                a->npl = 1;
            }
            
            return a;
        } catch (...) {
            // If comparison throws, re-throw
            throw;
        }
    }

public:
    /**
     * @brief default constructor
     */
    priority_queue() : root(nullptr), heap_size(0), cmp() {}

    /**
     * @brief copy constructor
     * @param other the priority_queue to be copied
     */
    priority_queue(const priority_queue& other) : root(nullptr), heap_size(0), cmp(other.cmp) {
        if (other.root) {
            root = copy_tree(other.root);
            heap_size = other.heap_size;
        }
    }

    /**
     * @brief deconstructor
     */
    ~priority_queue() {
        delete_tree(root);
    }

    /**
     * @brief Assignment operator
     * @param other the priority_queue to be assigned from
     * @return a reference to this priority_queue after assignment
     */
    priority_queue& operator=(const priority_queue& other) {
        if (this != &other) {
            Node* new_root = nullptr;
            if (other.root) {
                new_root = copy_tree(other.root);
            }
            delete_tree(root);
            root = new_root;
            heap_size = other.heap_size;
            cmp = other.cmp;
        }
        return *this;
    }

    /**
     * @brief get the top element of the priority queue.
     * @return a reference of the top element.
     * @throws container_is_empty if empty() returns true
     */
    const T& top() const {
        if (empty()) {
            throw container_is_empty();
        }
        return root->data;
    }

    /**
     * @brief push new element to the priority queue.
     * @param e the element to be pushed
     */
    void push(const T& e) {
        Node* new_node = new Node(e);
        try {
            root = merge_trees(root, new_node);
            heap_size++;
        } catch (...) {
            delete new_node;
            throw;
        }
    }

    /**
     * @brief delete the top element from the priority queue.
     * @throws container_is_empty if empty() returns true
     */
    void pop() {
        if (empty()) {
            throw container_is_empty();
        }
        Node* old_root = root;
        try {
            root = merge_trees(root->left, root->right);
            heap_size--;
            delete old_root;
        } catch (...) {
            // If merge throws, restore original state
            root = old_root;
            throw;
        }
    }

    /**
     * @brief return the number of elements in the priority queue.
     * @return the number of elements.
     */
    size_t size() const {
        return heap_size;
    }

    /**
     * @brief check if the container is empty.
     * @return true if it is empty, false otherwise.
     */
    bool empty() const {
        return heap_size == 0;
    }

    /**
     * @brief merge another priority_queue into this one.
     * The other priority_queue will be cleared after merging.
     * The complexity is at most O(logn).
     * @param other the priority_queue to be merged.
     */
    void merge(priority_queue& other) {
        if (this == &other) return;
        
        // Save current state for rollback
        Node* old_root = root;
        size_t old_size = heap_size;
        Node* other_root = other.root;
        size_t other_size = other.heap_size;
        
        try {
            root = merge_trees(root, other.root);
            heap_size += other.heap_size;
            other.root = nullptr;
            other.heap_size = 0;
        } catch (...) {
            // Restore both queues
            root = old_root;
            heap_size = old_size;
            other.root = other_root;
            other.heap_size = other_size;
            throw;
        }
    }
};

}

#endif
