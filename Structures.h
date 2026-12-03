//Linked Queue & BST search header file
//

#ifndef ESPORTS_STRUCTURES_H
#define ESPORTS_STRUCTURES_H
// Several headers use these templates

#include <cstddef>
#include <memory>
#include <vector>

using namespace std;

// The same queue template works with match IDs and with pairs of tree nodes.
// [Memory] The queue owns the entire chain. Its destructor releases each node.
template <class T>
class LinkedQueue {

private:

    class Node {

    private:

        T value_;
        Node* next_ = nullptr; // [Memory] Points to the next queue-owned node.

    public:

        explicit Node(const T& item) : value_(item) {}
        const T& getValue() const { return value_; }
        const Node* getNext() const { return next_; }
        Node* getNext() { return next_; }
        void setNext(Node* next) { next_ = next; }
    };

    Node* head_ = nullptr; // [Memory] Start here to release the chain.
    Node* tail_ = nullptr; // [Memory] Borrows the last node for fast insertion.
    size_t size_ = 0;
    void clear() noexcept;
    void swapWith(LinkedQueue& other) noexcept;

public:

    // deep-copy construction, copy assignment, and destruction.
    // The default constructor starts with empty links, and the move constructor transfers a built chain.
    LinkedQueue() = default;
    LinkedQueue(const LinkedQueue& other);
    LinkedQueue(LinkedQueue&& other) noexcept; // [Memory] Takes over the existing chain.
    LinkedQueue& operator=(LinkedQueue other) noexcept; // [Memory] Copy-and-swap also accepts moved queues.
    ~LinkedQueue();

    bool empty() const { return head_ == nullptr; }
    size_t size() const { return size_; }
    const T& front() const; // [Memory] Borrows the value for as long as that node exists.
    void enqueue(const T& value);
    void pop();
    bool erase(const T& value);
};

// An ordinary (unbalanced) BST. T's operator< determines traversal order.
template <class T>
class BinarySearchTree {

private:

    class Node {

    private:

        T value_;
        unique_ptr<Node> left_, right_; // [Memory] Each link owns one child subtree.

    public:

        explicit Node(const T& item) : value_(item) {}
        const T& getValue() const { return value_; }
        void setValue(const T& value) { value_ = value; }
        const Node* getLeft() const { return left_.get(); }
        const Node* getRight() const { return right_.get(); }
        // Only tree operations that rewire a branch need its owning link.
        unique_ptr<Node>& leftLink() { return left_; }
        unique_ptr<Node>& rightLink() { return right_; }
    };

    unique_ptr<Node> root_; // [Memory] The tree owns its root and, through it, its descendants.
    void clear() noexcept;

public:

    // [Memory] The empty tree starts with a null root. Copy construction clones the nodes.
    BinarySearchTree() = default;
    BinarySearchTree(const BinarySearchTree& other);
    BinarySearchTree(BinarySearchTree&& other) noexcept = default; // [Memory] Moves the root owner.
    BinarySearchTree& operator=(BinarySearchTree other) noexcept; // [Memory] Exchanges ownership with the argument.
    ~BinarySearchTree();

    bool insert(const T& value);
    bool erase(const T& value);
    vector<T> inOrder() const;
};

#include "Structures.tpp"
#endif // ESPORTS_STRUCTURES_H
