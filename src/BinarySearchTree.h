// Binary search tree for ordered standings.
#ifndef ESPORTS_BINARY_SEARCH_TREE_H
#define ESPORTS_BINARY_SEARCH_TREE_H

#include "OwningPtr.h"

#include <deque>

using namespace std;

							// An ordinary (unbalanced) BST. T's operator< determines traversal order.
template <class T>
class BinarySearchTree {
private:
    class Node {
    private:
        T value;
			        // Each child pointer owns the subtree beneath it.
        OwningPtr<Node> leftPtr;
        OwningPtr<Node> rightPtr;

    public:
        explicit Node(const T& item) : value(item) {}
        const T& getValue() const { return value; }
        void setValue(const T& newValue) { value = newValue; }
        const Node* getLeftPtr() const { return leftPtr.get(); }
        const Node* getRightPtr() const { return rightPtr.get(); }
       									 // Only tree operations that rewire a branch need its owning link.
        OwningPtr<Node>& leftLink() { return leftPtr; }
        OwningPtr<Node>& rightLink() { return rightPtr; }
    };

    OwningPtr<Node> rootPtr;						 // [Memory] The tree owns its root and, through it, its descendants.
    void clear() noexcept;

public:
 									   // [Memory] The empty tree starts with a null root. Copy construction clones the nodes.
    BinarySearchTree() = default;
    BinarySearchTree(const BinarySearchTree& other);
    BinarySearchTree(BinarySearchTree&& other) noexcept = default;	 // [Memory] Moves the root owner.
    BinarySearchTree& operator=(BinarySearchTree other) noexcept; 	// [Memory] Exchanges ownership with the argument.
    ~BinarySearchTree();

    bool insert(const T& value);
    bool erase(const T& value);
    deque<T> inOrder() const;
};

#include "BinarySearchTree.tpp"

#endif // ESPORTS_BINARY_SEARCH_TREE_H
