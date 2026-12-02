#pragma once

// Singly-linked list based Queue<T>.
// O(1) enqueue (push back), O(1) dequeue (pop front), O(1) front/back, O(1) empty, O(1) size.
// No dynamic array resizing; each node is allocated on enqueue and freed on dequeue.
template <typename T>
class Queue {
public:
    struct Node {
        T value;
        Node* next;
        Node(const T& v, Node* n = nullptr) : value(v), next(n) {}
    };

    Queue() : m_head(nullptr), m_tail(nullptr), m_size(0) {}
    ~Queue() { Clear(); }

    // O(1) - add to back
    void Enqueue(const T& value) {
        Node* node = new Node(value, nullptr);
        if (m_tail == nullptr) {
            m_head = node;
            m_tail = node;
        } else {
            m_tail->next = node;
            m_tail = node;
        }
        ++m_size;
    }

    // O(1) - remove from front
    void Dequeue() {
        if (m_head == nullptr) return;
        Node* old = m_head;
        m_head = m_head->next;
        if (m_head == nullptr) m_tail = nullptr;
        delete old;
        --m_size;
    }

    // O(1) - front element
    T& Front() { return m_head->value; }
    const T& Front() const { return m_head->value; }

    // O(1)
    bool Empty() const { return m_size == 0; }

    // O(1)
    int Size() const { return m_size; }

    // O(n) - frees all nodes
    void Clear() {
        Node* node = m_head;
        while (node != nullptr) {
            Node* next = node->next;
            delete node;
            node = next;
        }
        m_head = nullptr;
        m_tail = nullptr;
        m_size = 0;
    }

private:
    Node* m_head;
    Node* m_tail;
    int m_size;
};
