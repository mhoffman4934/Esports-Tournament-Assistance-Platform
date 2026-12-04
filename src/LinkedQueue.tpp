#ifndef ESPORTS_LINKED_QUEUE_TPP
#define ESPORTS_LINKED_QUEUE_TPP

#include <stdexcept>
#include <utility>

///////////////////////////////////////////////////
// [Memory] Exchange both ends and the count to swap complete chains.
template <class T>
void LinkedQueue<T>::swapWith(LinkedQueue& other) noexcept {
    swap(headPtr, other.headPtr);
    swap(tailPtr, other.tailPtr);
    swap(nodeCount, other.nodeCount);
}

///////////////////////////////////////////////////
// [Memory] Clone each node. The temporary queue cleans up if a copy throws.
template <class T>
LinkedQueue<T>::LinkedQueue(const LinkedQueue& other) {
    LinkedQueue copy;

    for (const Node* currentPtr = other.headPtr; currentPtr; currentPtr = currentPtr->getNextPtr()) {
        copy.enqueue(currentPtr->getValue());
    }

    swapWith(copy);
}

///////////////////////////////////////////////////
// [Memory] Take the chain in one swap and leave the source empty.
template <class T>
LinkedQueue<T>::LinkedQueue(LinkedQueue&& other) noexcept {
    swapWith(other);
}

///////////////////////////////////////////////////
// [Memory] Swap in the copy or moved chain. The argument frees the old nodes.
template <class T>
LinkedQueue<T>& LinkedQueue<T>::operator=(LinkedQueue other) noexcept {
    swapWith(other);
    return *this;
}

///////////////////////////////////////////////////
// Walk the chain once and restore the empty queue.
template <class T>
void LinkedQueue<T>::clear() noexcept {
    while (headPtr) {
        Node* removedPtr = headPtr;
        headPtr = headPtr->getNextPtr();
        delete removedPtr; // [Memory] Destroy the value and free one node after saving the next link.
    }

    tailPtr = nullptr;
    nodeCount = 0;
}

///////////////////////////////////////////////////
// [Memory] Release every node still in the queue.
template <class T>
LinkedQueue<T>::~LinkedQueue() { clear(); }

///////////////////////////////////////////////////
// Read the first item without removing it.
template <class T>
const T& LinkedQueue<T>::front() const {
    if (empty()) {
        throw out_of_range("The match queue is empty.");
    }

    return headPtr->getValue();
}

///////////////////////////////////////////////////
// Copy the values in FIFO order for reports. The queue keeps its nodes.
template <class T>
deque<T> LinkedQueue<T>::getValues() const {
    deque<T> values;

    for (const Node* currentPtr = headPtr; currentPtr; currentPtr = currentPtr->getNextPtr()) {
        values.push_back(currentPtr->getValue());
    }

    return values;
}

///////////////////////////////////////////////////
// Attach a new tail in constant time.
template <class T>
void LinkedQueue<T>::enqueue(const T& value) {
    Node* newNodePtr = new Node(value); // [Memory] Allocate one node and copy the value into it.

    if (tailPtr) {
        tailPtr->setNextPtr(newNodePtr);
    } else {
        headPtr = newNodePtr;
    }

    tailPtr = newNodePtr;
    ++nodeCount;
}

///////////////////////////////////////////////////
// Remove the front node and reset the tail if the queue is now empty.
template <class T>
void LinkedQueue<T>::pop() {
    if (empty()) {
        throw out_of_range("The match queue is empty.");
    }

    Node* removedPtr = headPtr;
    headPtr = removedPtr->getNextPtr();

    if (!headPtr) {
        tailPtr = nullptr;
    }

    delete removedPtr; // [Memory] Free the detached front node after repairing headPtr and tailPtr.
    --nodeCount;
}

///////////////////////////////////////////////////
// [Memory] Borrow two pointers to unlink the first matching node.
template <class T>
bool LinkedQueue<T>::erase(const T& value) {
    Node* previousPtr = nullptr;
    Node* currentPtr = headPtr;

    while (currentPtr && !(currentPtr->getValue() == value)) {
        previousPtr = currentPtr;
        currentPtr = currentPtr->getNextPtr();
    }

    if (!currentPtr) {
        return false;
    }

    if (previousPtr) {
        previousPtr->setNextPtr(currentPtr->getNextPtr());
    } else {
        headPtr = currentPtr->getNextPtr();
    }

    if (tailPtr == currentPtr) {
        tailPtr = previousPtr;
    }

    delete currentPtr; // [Memory] The node is unlinked, so it can be destroyed exactly once.
    --nodeCount;
    return true;
}

#endif // ESPORTS_LINKED_QUEUE_TPP
