#ifndef AVL_TREE_H
#define AVL_TREE_H

#include <algorithm>
#include <functional>
#include <iostream>
#include <vector>

// Self-Balancing Binary Search Tree (AVL Tree)
// Guarantees O(log N) lookup, insertion, and deletion by maintaining
// balance factor |height(left) - height(right)| <= 1.
// Supports:
// - Left-Left (Single Right Rotate)
// - Right-Right (Single Left Rotate)
// - Left-Right (Left Rotate child, then Right Rotate root)
// - Right-Left (Right Rotate child, then Left Rotate root)
// - In-order traversal (sorted output)
// - Range queries [minKey, maxKey]
template <typename Key, typename Value>
class AVLTree {
public:
    struct Node {
        Key key;
        Value value;
        int height;
        Node* left;
        Node* right;

        Node(const Key& k, const Value& v)
            : key(k), value(v), height(1), left(nullptr), right(nullptr) {}
    };

private:
    Node* root = nullptr;
    std::size_t nodeCount = 0;

    int getHeight(Node* node) const {
        return node ? node->height : 0;
    }

    int getBalanceFactor(Node* node) const {
        return node ? getHeight(node->left) - getHeight(node->right) : 0;
    }

    void updateHeight(Node* node) {
        if (node) {
            node->height = 1 + std::max(getHeight(node->left), getHeight(node->right));
        }
    }

    // Right rotation around y (fixing Left-Left imbalance)
    //        y                            x
    //       / \                          / \
    //      x   T3   -- rightRotate ->   T1  y
    //     / \                              / \
    //    T1  T2                           T2  T3
    Node* rotateRight(Node* y) {
        Node* x = y->left;
        Node* T2 = x->right;

        x->right = y;
        y->left = T2;

        updateHeight(y);
        updateHeight(x);

        return x;
    }

    // Left rotation around x (fixing Right-Right imbalance)
    //      x                               y
    //     / \                             / \
    //    T1  y      -- leftRotate ->     x   T3
    //       / \                         / \
    //      T2  T3                      T1  T2
    Node* rotateLeft(Node* x) {
        Node* y = x->right;
        Node* T2 = y->left;

        y->left = x;
        x->right = T2;

        updateHeight(x);
        updateHeight(y);

        return y;
    }

    Node* insertNode(Node* node, const Key& key, const Value& value) {
        if (!node) {
            nodeCount++;
            return new Node(key, value);
        }

        if (key < node->key) {
            node->left = insertNode(node->left, key, value);
        } else if (node->key < key) {
            node->right = insertNode(node->right, key, value);
        } else {
            // Update existing value
            node->value = value;
            return node;
        }

        updateHeight(node);
        int balance = getBalanceFactor(node);

        // Case 1: Left-Left
        if (balance > 1 && key < node->left->key) {
            return rotateRight(node);
        }

        // Case 2: Right-Right
        if (balance < -1 && node->right->key < key) {
            return rotateLeft(node);
        }

        // Case 3: Left-Right
        if (balance > 1 && node->left->key < key) {
            node->left = rotateLeft(node->left);
            return rotateRight(node);
        }

        // Case 4: Right-Left
        if (balance < -1 && key < node->right->key) {
            node->right = rotateRight(node->right);
            return rotateLeft(node);
        }

        return node;
    }

    Node* findMinNode(Node* node) const {
        Node* current = node;
        while (current && current->left) {
            current = current->left;
        }
        return current;
    }

    Node* removeNode(Node* node, const Key& key) {
        if (!node) return nullptr;

        if (key < node->key) {
            node->left = removeNode(node->left, key);
        } else if (node->key < key) {
            node->right = removeNode(node->right, key);
        } else {
            // Node found
            if (!node->left || !node->right) {
                Node* temp = node->left ? node->left : node->right;
                if (!temp) {
                    temp = node;
                    node = nullptr;
                } else {
                    *node = *temp;
                }
                delete temp;
                nodeCount--;
            } else {
                Node* temp = findMinNode(node->right);
                node->key = temp->key;
                node->value = temp->value;
                node->right = removeNode(node->right, temp->key);
            }
        }

        if (!node) return nullptr;

        updateHeight(node);
        int balance = getBalanceFactor(node);

        if (balance > 1 && getBalanceFactor(node->left) >= 0)
            return rotateRight(node);

        if (balance > 1 && getBalanceFactor(node->left) < 0) {
            node->left = rotateLeft(node->left);
            return rotateRight(node);
        }

        if (balance < -1 && getBalanceFactor(node->right) <= 0)
            return rotateLeft(node);

        if (balance < -1 && getBalanceFactor(node->right) > 0) {
            node->right = rotateRight(node->right);
            return rotateLeft(node);
        }

        return node;
    }

    void destroyTree(Node* node) {
        if (node) {
            destroyTree(node->left);
            destroyTree(node->right);
            delete node;
        }
    }

    void inOrderTraversal(Node* node, const std::function<void(const Key&, const Value&)>& visitor) const {
        if (!node) return;
        inOrderTraversal(node->left, visitor);
        visitor(node->key, node->value);
        inOrderTraversal(node->right, visitor);
    }

    void inOrderDescending(Node* node, const std::function<void(const Key&, const Value&)>& visitor) const {
        if (!node) return;
        inOrderDescending(node->right, visitor);
        visitor(node->key, node->value);
        inOrderDescending(node->left, visitor);
    }

    void rangeQueryHelper(Node* node, const Key& low, const Key& high,
                          std::vector<std::pair<Key, Value>>& results) const {
        if (!node) return;
        if (low < node->key) {
            rangeQueryHelper(node->left, low, high, results);
        }
        if (!(node->key < low) && !(high < node->key)) {
            results.emplace_back(node->key, node->value);
        }
        if (node->key < high) {
            rangeQueryHelper(node->right, low, high, results);
        }
    }

public:
    AVLTree() = default;

    ~AVLTree() {
        clear();
    }

    AVLTree(const AVLTree&) = delete;
    AVLTree& operator=(const AVLTree&) = delete;

    AVLTree(AVLTree&& other) noexcept
        : root(other.root), nodeCount(other.nodeCount) {
        other.root = nullptr;
        other.nodeCount = 0;
    }

    AVLTree& operator=(AVLTree&& other) noexcept {
        if (this != &other) {
            clear();
            root = other.root;
            nodeCount = other.nodeCount;
            other.root = nullptr;
            other.nodeCount = 0;
        }
        return *this;
    }

    void insert(const Key& key, const Value& value) {
        root = insertNode(root, key, value);
    }

    void remove(const Key& key) {
        root = removeNode(root, key);
    }

    const Value* find(const Key& key) const {
        Node* current = root;
        while (current) {
            if (key < current->key) {
                current = current->left;
            } else if (current->key < key) {
                current = current->right;
            } else {
                return &current->value;
            }
        }
        return nullptr;
    }

    Value* find(const Key& key) {
        Node* current = root;
        while (current) {
            if (key < current->key) {
                current = current->left;
            } else if (current->key < key) {
                current = current->right;
            } else {
                return &current->value;
            }
        }
        return nullptr;
    }

    bool contains(const Key& key) const {
        return find(key) != nullptr;
    }

    std::size_t size() const { return nodeCount; }
    bool empty() const { return nodeCount == 0; }
    int treeHeight() const { return getHeight(root); }

    void clear() {
        destroyTree(root);
        root = nullptr;
        nodeCount = 0;
    }

    // Traverses in ascending sorted order
    void forEach(const std::function<void(const Key&, const Value&)>& visitor) const {
        inOrderTraversal(root, visitor);
    }

    // Traverses in descending sorted order (ideal for Leaderboards / High Scores)
    void forEachDescending(const std::function<void(const Key&, const Value&)>& visitor) const {
        inOrderDescending(root, visitor);
    }

    // Returns all elements with low <= key <= high in sorted order
    std::vector<std::pair<Key, Value>> rangeQuery(const Key& low, const Key& high) const {
        std::vector<std::pair<Key, Value>> results;
        rangeQueryHelper(root, low, high, results);
        return results;
    }
};

#endif // AVL_TREE_H
