// Linked queue used by the match schedule and tree copy.
#ifndef ESPORTS_LINKED_QUEUE_H
#define ESPORTS_LINKED_QUEUE_H

#include <cstddef>
#include <deque>

using namespace std;

					// The same queue template works with match IDs and with pairs of tree nodes.
					// [Memory] The queue owns the entire chain. Its destructor releases each node.
template <class T>
class LinkedQueue {
private:
    class Node {
    private:
        T value;
        Node* nextPtr = nullptr;			 // [Memory] Points to the next queue-owned node.

    public:
        explicit Node(const T& item) : value(item) {}
        const T& getValue() const { return value; }
        const Node* getNextPtr() const { return nextPtr; }
        Node* getNextPtr() { return nextPtr; }
        void setNextPtr(Node* newNextPtr) { nextPtr = newNextPtr; }
    };

    Node* headPtr = nullptr; 				// [Memory] Start here to release the chain.
    Node* tailPtr = nullptr;				 // [Memory] Borrows the last node for fast insertion.
    size_t nodeCount = 0;
    void clear() noexcept;
    void swapWith(LinkedQueue& other) noexcept;

public:
  							  // Copies own separate node chains.
  							  // The default constructor starts with empty links, and the move constructor transfers a built chain.
    LinkedQueue() = default;
    LinkedQueue(const LinkedQueue& other);
    LinkedQueue(LinkedQueue&& other) noexcept; 			// [Memory] Takes over the existing chain.
    LinkedQueue& operator=(LinkedQueue other) noexcept; 	// [Memory] Copy-and-swap also accepts moved queues.
    ~LinkedQueue();

    bool empty() const { return headPtr == nullptr; }
    size_t size() const { return nodeCount; }
    const T& front() const;					 // [Memory] Borrows the value for as long as that node exists.
    deque<T> getValues() const;
    void enqueue(const T& value);
    void pop();
    bool erase(const T& value);
};

#include "LinkedQueue.tpp"

#endif // ESPORTS_LINKED_QUEUE_H
