
#ifndef ESPORTS_STRUCTURES_TPP
#define ESPORTS_STRUCTURES_TPP

//Template Implementation File for Linked Queue & BST functionality
// Template definitions are included by Structures.h so each caller can instantiate them.
#include <stdexcept>
#include <utility>

// ---------------------------
// [Memory] Exchange both ends and the count to swap complete chains.
template <class T>
void LinkedQueue<T>::swapWith(LinkedQueue& other) noexcept {
    swap(head_, other.head_);
    swap(tail_, other.tail_);
    swap(size_, other.size_);
}

// ---------------------------
// [Memory] Clone each node. The temporary queue cleans up if a copy throws.
template <class T>
LinkedQueue<T>::LinkedQueue(const LinkedQueue& other) {
    LinkedQueue copy;
    for (const Node* p = other.head_; p; p = p->getNext())
        copy.enqueue(p->getValue());
    swapWith(copy);
}

// ---------------------------
// [Memory] Take the chain in one swap and leave the source empty.
template <class T>
LinkedQueue<T>::LinkedQueue(LinkedQueue&& other) noexcept {
    swapWith(other);
}

// ---------------------------
// [Memory] Swap in the copy or moved chain. The argument frees the old nodes.
template <class T>
LinkedQueue<T>& LinkedQueue<T>::operator=(LinkedQueue other) noexcept {
    swapWith(other);
    return *this;
}

// ---------------------------
// Walk the chain once and restore the empty queue.
template <class T>
void LinkedQueue<T>::clear() noexcept {
    while (head_) {
        Node* old = head_;
        head_ = head_->getNext();
        delete old; // [Memory] Destroy the value and free one node after saving the next link.
    }
    tail_ = nullptr;
    size_ = 0;
}

// ---------------------------
// [Memory] Release every node still in the queue.
template <class T>
LinkedQueue<T>::~LinkedQueue() { clear(); }

// ---------------------------
// Read the first item without removing it.
template <class T>
const T& LinkedQueue<T>::front() const {
    if (empty()) throw out_of_range("The match queue is empty.");
    return head_->getValue();
}

// ---------------------------
// Attach a new tail in constant time.
template <class T>
void LinkedQueue<T>::enqueue(const T& value) {
    Node* node = new Node(value); // [Memory] Allocate one node and copy the value into it.
    if (tail_) tail_->setNext(node);
    else head_ = node;
    tail_ = node;
    ++size_;
}

// ---------------------------
// Remove the front node and reset the tail if the queue is now empty.
template <class T>
void LinkedQueue<T>::pop() {
    if (empty()) throw out_of_range("The match queue is empty.");
    Node* old = head_;
    head_ = old->getNext();
    if (!head_) tail_ = nullptr;
    delete old; // [Memory] Free the detached front node after repairing head_ and tail_.
    --size_;
}

// ---------------------------
// [Memory] Borrow two pointers to unlink the first matching node.
template <class T>
bool LinkedQueue<T>::erase(const T& value) {
    Node* previous = nullptr;
    Node* current = head_;
    while (current && !(current->getValue() == value)) {
        previous = current;
        current = current->getNext();
    }
    if (!current) return false;
    if (previous) previous->setNext(current->getNext());
    else head_ = current->getNext();
    if (tail_ == current) tail_ = previous;
    delete current; // [Memory] The node is unlinked, so it can be destroyed exactly once.
    --size_;
    return true;
}

// ---------------------------
// Copy the tree in breadth-first order to preserve its shape.
template <class T>
BinarySearchTree<T>::BinarySearchTree(const BinarySearchTree& other) {
    if (!other.root_) return;
    BinarySearchTree copy;
    // [Memory] Allocate an independent root. The temporary tree owns the partial copy if cloning throws.
    copy.root_ = make_unique<Node>(other.root_->getValue());

    // The queue of pairs is a cascading template. Each pair matches an original node to its copy.
    // [Memory] The queue borrows both addresses. Each tree owns its nodes.
    LinkedQueue<pair<const Node*, Node*>> pending;
    pending.enqueue({other.root_.get(), copy.root_.get()});
    while (!pending.empty()) {
        auto [source, target] = pending.front(); // [Memory] Copy the two addresses before popping the pair.
        pending.pop();
        // [Memory] Each make_unique creates a distinct child owned by the corresponding target link.
        if (const Node* left = source->getLeft()) {
            auto& link = target->leftLink();
            link = make_unique<Node>(left->getValue());
            pending.enqueue({left, link.get()});
        }
        if (const Node* right = source->getRight()) {
            auto& link = target->rightLink();
            link = make_unique<Node>(right->getValue());
            pending.enqueue({right, link.get()});
        }
    }
    root_.swap(copy.root_); // [Memory] Adopt the finished copy after every allocation succeeds.
}

// ---------------------------
// [Memory] Swap roots so the argument releases the old tree on return.
template <class T>
BinarySearchTree<T>& BinarySearchTree<T>::operator=(BinarySearchTree other) noexcept {
    root_.swap(other.root_);
    return *this;
}

// ---------------------------
// [Memory] Rotate left children up and free one node at a time, even in a one-sided tree.
template <class T>
void BinarySearchTree<T>::clear() noexcept {
    while (root_) {
        auto old = move(root_);
        if (old->getLeft()) {
            root_ = move(old->leftLink());
            old->leftLink() = move(root_->rightLink());
            root_->rightLink() = move(old);
        } else {
            root_ = move(old->rightLink());
        }
    }
}

// ---------------------------
// [Memory] Release the tree iteratively.
template <class T>
BinarySearchTree<T>::~BinarySearchTree() { clear(); }

// ---------------------------
// [Memory] Find an empty owning link. An equal key is already in the tree.
template <class T>
bool BinarySearchTree<T>::insert(const T& value) {
    auto* link = &root_;
    while (*link) {
        if (value < (*link)->getValue()) link = &(*link)->leftLink();
        else if ((*link)->getValue() < value) link = &(*link)->rightLink();
        else return false;
    }
    *link = make_unique<Node>(value); // [Memory] Allocate one node directly into the empty owning slot.
    return true;
}

// ---------------------------
// [Memory] Find the owning link so the surviving child can be reattached.
template <class T>
bool BinarySearchTree<T>::erase(const T& value) {
    auto* link = &root_;
    while (*link) {
        if (value < (*link)->getValue()) link = &(*link)->leftLink();
        else if ((*link)->getValue() < value) link = &(*link)->rightLink();
        else break;
    }
    if (!*link) return false;
    if ((*link)->getLeft() && (*link)->getRight()) {
        // Replace a two-child node with the smallest larger key.
        auto* successor = &(*link)->rightLink();
        while ((*successor)->getLeft()) successor = &(*successor)->leftLink();
        (*link)->setValue((*successor)->getValue());
        link = successor;
    }
    // [Memory] Move the surviving child into place before the detached node is freed.
    auto old = move(*link);
    if (old->getLeft()) *link = move(old->leftLink());
    else *link = move(old->rightLink());
    return true;
}

// ---------------------------
// [Memory] Use borrowed node addresses for traversal and return the values in order.
template <class T>
vector<T> BinarySearchTree<T>::inOrder() const {
    vector<T> ordered;
    vector<const Node*> ancestors;
    const Node* node = root_.get();
    while (node || !ancestors.empty()) {
        while (node) {
            ancestors.push_back(node);
            node = node->getLeft();
        }
        node = ancestors.back();
        ancestors.pop_back();
        ordered.push_back(node->getValue());
        node = node->getRight();
    }
    return ordered;
}

#endif // ESPORTS_STRUCTURES_TPP
