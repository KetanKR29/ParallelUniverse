#pragma once

// Singly-linked list based Stack<T>.
// O(1) push (push front), O(1) pop (pop front), O(1) top, O(1) empty, O(1) size.
// Used for menu/pause screen navigation (LIFO).
template <typename T>
class Stack {
public:
    struct Node {
        T value;
        Node* next;
        Node(const T& v, Node* n = nullptr) : value(v), next(n) {}
    };

    Stack() : m_top(nullptr), m_size(0) {}
    ~Stack() { Clear(); }

    // O(1) - push onto top
    void Push(const T& value) {
        m_top = new Node(value, m_top);
        ++m_size;
    }

    // O(1) - pop from top
    void Pop() {
        if (m_top == nullptr) return;
        Node* old = m_top;
        m_top = m_top->next;
        delete old;
        --m_size;
    }

    // O(1) - top element
    T& Top() { return m_top->value; }
    const T& Top() const { return m_top->value; }

    // O(1)
    bool Empty() const { return m_size == 0; }

    // O(1)
    int Size() const { return m_size; }

    // O(n) - frees all nodes
    void Clear() {
        Node* node = m_top;
        while (node != nullptr) {
            Node* next = node->next;
            delete node;
            node = next;
        }
        m_top = nullptr;
        m_size = 0;
    }

private:
    Node* m_top;
    int m_size;
};
