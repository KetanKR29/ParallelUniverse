#pragma once

#include "Car.h"

// Singly linked list node. Does NOT own the Car object.
// Behaviour: Encapsulation (node links are private to CarList).
struct CarNode {
    Car* car;
    CarNode* next;

    CarNode(Car* c, CarNode* n = nullptr) : car(c), next(n) {}
};

// Hand-written singly linked list. Does NOT own the Car objects (Game does).
// The list owns the CarNode allocations and frees them in the destructor.
// Behaviour: Encapsulation (head/tail/node pointers private), Inheritance
// (CarNode holds Car pointers).
class CarList {
public:
    CarList();
    ~CarList();

    // Insertion
    // PushBack: O(1) (tail pointer maintained)
    void PushBack(Car* car);
    // PushFront: O(1)
    void PushFront(Car* car);
    // InsertAfter: O(1) given the node; O(n) to find node by car pointer
    void InsertAfter(CarNode* node, Car* car);
    // InsertAfter by car pointer: O(n) search + O(1) insert
    void InsertAfter(Car* existingCar, Car* newCar);

    // Removal
    // Remove by car pointer: O(n) search + O(1) unlink
    void Remove(Car* car);
    // RemoveNode: O(1) given the node (with predecessor tracking O(n))
    void RemoveNode(CarNode* node);
    // Clear: O(n)
    void Clear();

    // Access
    // Head: O(1), Tail: O(1), Empty: O(1)
    CarNode* Head() const { return m_head; }
    CarNode* Tail() const { return m_tail; }
    bool Empty() const { return m_head == nullptr; }

    // Traversal helper: call func(node) for each node. O(n).
    template <typename Func>
    void ForEach(Func func) const {
        CarNode* node = m_head;
        while (node != nullptr) {
            func(node);
            node = node->next;
        }
    }

    // Reverse the list in place. O(n) time, O(1) extra space.
    void Reverse();

private:
    CarNode* m_head;
    CarNode* m_tail;
};
