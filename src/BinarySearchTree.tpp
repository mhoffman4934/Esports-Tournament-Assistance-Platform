#ifndef ESPORTS_BINARY_SEARCH_TREE_TPP
#define ESPORTS_BINARY_SEARCH_TREE_TPP

#include "LinkedQueue.h"

#include <memory>
#include <stack>
#include <utility>

///////////////////////////////////////////////////
// Copy the tree in breadth-first order to preserve its shape.
template <class T>
BinarySearchTree<T>::BinarySearchTree(const BinarySearchTree& other) {
    if (!other.rootPtr) {
        return;
    }

    BinarySearchTree copy;
    // [Memory] Allocate an independent root. The temporary tree owns the partial copy if cloning throws.
    copy.rootPtr = make_unique<Node>(other.rootPtr->getValue());

    // The queue of pairs is a cascading template. Each pair matches an original node to its copy.
    // [Memory] The queue borrows both addresses. Each tree owns its nodes.
    LinkedQueue<pair<const Node*, Node*>> pending;
    pending.enqueue({other.rootPtr.get(), copy.rootPtr.get()});

    while (!pending.empty()) {
        auto [sourcePtr, copyPtr] = pending.front(); // [Memory] Copy the two addresses before popping the pair.
        pending.pop();

        // [Memory] Each make_unique creates a distinct child owned by the corresponding target link.
        if (const Node* leftChildPtr = sourcePtr->getLeftPtr()) {
            auto& childPtr = copyPtr->leftLink();
            childPtr = make_unique<Node>(leftChildPtr->getValue());
            pending.enqueue({leftChildPtr, childPtr.get()});
        }

        if (const Node* rightChildPtr = sourcePtr->getRightPtr()) {
            auto& childPtr = copyPtr->rightLink();
            childPtr = make_unique<Node>(rightChildPtr->getValue());
            pending.enqueue({rightChildPtr, childPtr.get()});
        }
    }

    rootPtr.swap(copy.rootPtr); // [Memory] Adopt the finished copy after every allocation succeeds.
}

///////////////////////////////////////////////////
// [Memory] Swap roots so the argument releases the old tree on return.
template <class T>
BinarySearchTree<T>& BinarySearchTree<T>::operator=(BinarySearchTree other) noexcept {
    rootPtr.swap(other.rootPtr);
    return *this;
}

///////////////////////////////////////////////////
// [Memory] Rotate left children up and free one node at a time, even in a one-sided tree.
template <class T>
void BinarySearchTree<T>::clear() noexcept {
    while (rootPtr) {
        auto oldRootPtr = move(rootPtr);

        if (oldRootPtr->getLeftPtr()) {
            rootPtr = move(oldRootPtr->leftLink());
            oldRootPtr->leftLink() = move(rootPtr->rightLink());
            rootPtr->rightLink() = move(oldRootPtr);
        } else {
            rootPtr = move(oldRootPtr->rightLink());
        }
    }
}

///////////////////////////////////////////////////
// [Memory] Release the tree iteratively.
template <class T>
BinarySearchTree<T>::~BinarySearchTree() { clear(); }

///////////////////////////////////////////////////
// [Memory] Find an empty owning link. An equal key is already in the tree.
template <class T>
bool BinarySearchTree<T>::insert(const T& value) {
    auto* linkPtr = &rootPtr;

    while (*linkPtr) {
        if (value < (*linkPtr)->getValue()) {
            linkPtr = &(*linkPtr)->leftLink();
        } else if ((*linkPtr)->getValue() < value) {
            linkPtr = &(*linkPtr)->rightLink();
        } else {
            return false;
        }
    }

    *linkPtr = make_unique<Node>(value); // [Memory] Allocate one node directly into the empty owning slot.
    return true;
}

///////////////////////////////////////////////////
// [Memory] Find the owning link so the surviving child can be reattached.
template <class T>
bool BinarySearchTree<T>::erase(const T& value) {
    auto* linkPtr = &rootPtr;

    while (*linkPtr) {
        if (value < (*linkPtr)->getValue()) {
            linkPtr = &(*linkPtr)->leftLink();
        } else if ((*linkPtr)->getValue() < value) {
            linkPtr = &(*linkPtr)->rightLink();
        } else {
            break;
        }
    }

    if (!*linkPtr) {
        return false;
    }

    if ((*linkPtr)->getLeftPtr() && (*linkPtr)->getRightPtr()) {
        // Replace a two-child node with the smallest larger key.
        auto* successorLinkPtr = &(*linkPtr)->rightLink();

        while ((*successorLinkPtr)->getLeftPtr()) {
            successorLinkPtr = &(*successorLinkPtr)->leftLink();
        }

        (*linkPtr)->setValue((*successorLinkPtr)->getValue());
        linkPtr = successorLinkPtr;
    }

    // [Memory] Move the surviving child into place before the detached node is freed.
    auto removedPtr = move(*linkPtr);

    if (removedPtr->getLeftPtr()) {
        *linkPtr = move(removedPtr->leftLink());
    } else {
        *linkPtr = move(removedPtr->rightLink());
    }

    return true;
}

///////////////////////////////////////////////////
// [Memory] Use borrowed node addresses for traversal and return the values in order.
template <class T>
deque<T> BinarySearchTree<T>::inOrder() const {
    deque<T> ordered;
    stack<const Node*> ancestorPtrs;
    const Node* currentPtr = rootPtr.get();

    while (currentPtr || !ancestorPtrs.empty()) {
        while (currentPtr) {
            ancestorPtrs.push(currentPtr);
            currentPtr = currentPtr->getLeftPtr();
        }

        currentPtr = ancestorPtrs.top();
        ancestorPtrs.pop();
        ordered.push_back(currentPtr->getValue());
        currentPtr = currentPtr->getRightPtr();
    }

    return ordered;
}

#endif // ESPORTS_BINARY_SEARCH_TREE_TPP
