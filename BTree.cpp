//
// Created by Trey Pierce on 11/10/26.
//

#include "BTree.h"

#include <algorithm>
#include <optional>
#include <utility>
#include <cstdint>
#include <stdexcept>

template <typename T>
BTree<T>::BTree(const uint32_t degree) : degree(std::max(degree, static_cast<uint32_t>(2))) {
}

template <typename T>
BTree<T>::~BTree() {
    delete root;
}

template <typename T>
BTree<T>::Node::~Node() {
    for (const auto& child : children) {
        delete child;
    }
}

template <typename T>
uint32_t BTree<T>::Node::lowerBound(KeyType key) const {
    return std::ranges::lower_bound(keys, key, {}, &Key::key) - keys.begin();
}

template <typename T>
uint32_t BTree<T>::Node::stealKey(Node* node, const uint32_t index) {
    const Key key{node->keys[index]};

    node->keys.erase(node->keys.begin() + index);

    --node->numKeys;
    ++numKeys;

    const uint32_t pos{lowerBound(key.key)};
    keys.insert(keys.begin() + pos, key);

    return pos;
}

template <typename T>
BTree<T>::Node* BTree<T>::Node::split() {
    Node* newParent{parent}; // the new parent of this and the other node that this splits into

    if (parent == nullptr) {
        newParent = new Node{degree};
    }

    Node* newNode{new Node{degree, newParent}}; // takes top half of this keys
    const uint32_t middle{numKeys / 2};

    newNode->leaf = leaf;
    newNode->keys.assign(keys.begin() + middle + 1, keys.end()); // steal the keys
    newNode->numKeys = numKeys - middle - 1;

    keys.erase(keys.begin() + middle + 1, keys.end()); // remove stolen keys

    numKeys -= newNode->numKeys;

    if (!leaf) { // steal the children
        newNode->children.assign(children.begin() + middle + 1, children.end());

        children.erase(children.begin() + middle + 1, children.end());
    }

    for (const auto& child : newNode->children) {
        child->parent = newNode;
    }

    uint32_t newIndex{newParent->stealKey(this, middle)}; // take this median key

    if (parent != newParent) {
        parent = newParent; // make this child of the new parent

        parent->children.push_back(this); // children are empty, pushing this then newNode should have correct ordering
        parent->children.push_back(newNode);
    } else {
        parent->children.insert(parent->children.begin() + newIndex + 1, newNode);
    }

    newParent->leaf = false;

    if (newParent-> numKeys > (2 * newParent->degree) - 1) {
        newParent->split();
    }

    return newNode;
}

template <typename T>
void BTree<T>::Node::insertKeyAt(KeyType key, T& value, const uint32_t index) {
    keys.insert(keys.begin() + index, Key{key, value});

    ++numKeys;
}

template <typename T>
std::pair<typename BTree<T>::Node*, uint32_t> BTree<T>::Node::insertKey(KeyType key, T& value) {
    if (!leaf) {
        Node* curNode{this};

        while (!curNode->leaf) {
            uint32_t pos{curNode->lowerBound(key)};

            if (pos < curNode->numKeys && curNode->keys[pos].key == key) {
                curNode->keys[pos].value = value;

                return std::pair{curNode, pos};
            }

            curNode = curNode->children[pos];
        }

        return curNode->insertKey(key, value);
    }

    if (numKeys == (2 * degree) - 1) {
        if (const uint32_t pos{lowerBound(key)}; pos < numKeys && keys[pos].key == key) {
            keys[pos].value = value;

            return std::pair{this, pos};
        }

        const KeyType oldKey{keys[numKeys / 2].key};
        Node* newNode{split()};

        if (oldKey < key) {
            return newNode->insertKey(key, value);
        }

        return insertKey(key, value);
    }

    uint32_t pos{lowerBound(key)};

    if (pos < numKeys && keys[pos].key == key) {
        keys[pos].value = value;
    } else {
        insertKeyAt(key, value, pos);
    }

    return std::pair{this, pos};
}

template <typename T>
void BTree<T>::insert(KeyType key, T value) {
    root->insertKey(key, value);

    if (root->parent != nullptr) {
        root = root->parent;
    }
}

template <typename T>
void BTree<T>::Node::mergeChildren(const uint32_t index) {
    Node* left{children[index]};
    Node* right{children[index + 1]};

    left->stealKey(this, index); // pull the separating key down into left
    left->keys.insert(left->keys.end(), right->keys.begin(), right->keys.end()); // then append all of right
    left->numKeys += right->numKeys;

    for (const auto& child : right->children) {
        child->parent = left;
    }

    left->children.insert(left->children.end(), right->children.begin(), right->children.end());
    right->children.clear(); // left owns these now, don't let ~Node delete them

    children.erase(children.begin() + index + 1);

    delete right;
}

template <typename T>
uint32_t BTree<T>::Node::fillChild(const uint32_t index) {
    Node* child{children[index]};

    if (child->numKeys >= degree) { // already has a key to spare
        return index;
    }

    if (index > 0 && children[index - 1]->numKeys >= degree) { // rotate a key over from the left sibling
        Node* sibling{children[index - 1]};

        child->stealKey(this, index - 1);
        stealKey(sibling, sibling->numKeys - 1);

        if (!sibling->leaf) { // the siblings last child comes along with it
            Node* moved{sibling->children.back()};

            sibling->children.pop_back();
            child->children.insert(child->children.begin(), moved);
            moved->parent = child;
        }

        return index;
    }

    if (index < numKeys && children[index + 1]->numKeys >= degree) { // rotate a key over from the right sibling
        Node* sibling{children[index + 1]};

        child->stealKey(this, index);
        stealKey(sibling, 0);

        if (!sibling->leaf) { // the siblings first child comes along with it
            Node* moved{sibling->children.front()};

            sibling->children.erase(sibling->children.begin());
            child->children.push_back(moved);
            moved->parent = child;
        }

        return index;
    }

    if (index < numKeys) { // neither sibling can spare a key, merge with one instead
        mergeChildren(index);

        return index;
    }

    mergeChildren(index - 1);

    return index - 1; // child was folded into its left sibling
}

template <typename T>
void BTree<T>::Node::removeKey(KeyType key) {
    const uint32_t pos{lowerBound(key)};

    if (pos < numKeys && keys[pos].key == key) {
        if (leaf) { // fillChild guarantees this leaf can afford to lose a key
            keys.erase(keys.begin() + pos);

            --numKeys;

            return;
        }

        Node* left{children[pos]};
        Node* right{children[pos + 1]};

        if (left->numKeys >= degree) { // replace with predecessor, then remove the predecessor
            const Node* predecessor{left};

            while (!predecessor->leaf) {
                predecessor = predecessor->children[predecessor->numKeys];
            }

            keys[pos] = predecessor->keys.back();

            left->removeKey(keys[pos].key);
        } else if (right->numKeys >= degree) { // replace with successor, then remove the successor
            const Node* successor{right};

            while (!successor->leaf) {
                successor = successor->children.front();
            }

            keys[pos] = successor->keys.front();

            right->removeKey(keys[pos].key);
        } else { // both children are minimal, merge them around the key and remove it from there
            mergeChildren(pos);

            left->removeKey(key);
        }

        return;
    }

    if (leaf) {
        return; // key does not exist in tree, nothing to remove
    }

    children[fillChild(pos)]->removeKey(key);
}

template <typename T>
void BTree<T>::remove(KeyType key) {
    root->removeKey(key);

    if (root->numKeys == 0 && !root->leaf) { // root was merged away, its only child becomes the new root
        Node* oldRoot{root};

        root = root->children.front();
        root->parent = nullptr;

        oldRoot->children.clear();

        delete oldRoot;
    }
}

template <typename T>
std::optional<std::pair<typename BTree<T>::Node*, uint32_t>> BTree<T>::Node::search(KeyType key) {
    uint32_t child{lowerBound(key)};

    if (child < numKeys && keys[child].key == key) {
        return std::pair{this, child};
    }

    if (!leaf) {
        return children[child]->search(key);
    }

    return std::nullopt; // value does not exist in tree, let caller know
}

template <typename T>
std::optional<T> BTree<T>::search(KeyType key) const {
    if (const std::optional res{root->search(key)}; res.has_value()) {
        return res->first->keys[res->second].value;
    }

    return std::nullopt;
}

template <typename T>
void BTree<T>::forEach(const std::function<void(T&)>& action) {
    root->forEach(action);
}

template <typename T>
void BTree<T>::Node::forEach(const std::function<void(T&)>& action) {
    for (uint32_t i = 0; i < numKeys; ++i) {
        if (!leaf) {
            children[i]->forEach(action);
        }
        action(keys[i].value);
    }

    if (!leaf) {
        children[numKeys]->forEach(action);
    }
}