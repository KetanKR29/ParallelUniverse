#include "CarList.h"

CarList::CarList() : m_head(nullptr), m_tail(nullptr) {}

CarList::~CarList() {
    Clear();
}

void CarList::PushBack(Car* car) {
    // O(1) - tail pointer maintained
    CarNode* node = new CarNode(car, nullptr);
    if (m_tail == nullptr) {
        m_head = node;
        m_tail = node;
    } else {
        m_tail->next = node;
        m_tail = node;
    }
}

void CarList::PushFront(Car* car) {
    // O(1)
    CarNode* node = new CarNode(car, m_head);
    m_head = node;
    if (m_tail == nullptr) {
        m_tail = node;
    }
}

void CarList::InsertAfter(CarNode* node, Car* car) {
    // O(1) given the node
    if (node == nullptr) {
        PushFront(car);
        return;
    }
    CarNode* newNode = new CarNode(car, node->next);
    node->next = newNode;
    if (node == m_tail) {
        m_tail = newNode;
    }
}

void CarList::InsertAfter(Car* existingCar, Car* newCar) {
    // O(n) search + O(1) insert
    CarNode* node = m_head;
    while (node != nullptr) {
        if (node->car == existingCar) {
            InsertAfter(node, newCar);
            return;
        }
        node = node->next;
    }
}

void CarList::Remove(Car* car) {
    // O(n) search + O(1) unlink
    CarNode* prev = nullptr;
    CarNode* node = m_head;
    while (node != nullptr) {
        if (node->car == car) {
            if (prev == nullptr) {
                m_head = node->next;
            } else {
                prev->next = node->next;
            }
            if (node == m_tail) {
                m_tail = prev;
            }
            delete node;
            return;
        }
        prev = node;
        node = node->next;
    }
}

void CarList::RemoveNode(CarNode* node) {
    // O(n) to find predecessor + O(1) unlink
    if (node == nullptr) return;
    if (node == m_head) {
        m_head = m_head->next;
        if (m_head == nullptr) m_tail = nullptr;
        delete node;
        return;
    }
    CarNode* prev = m_head;
    while (prev != nullptr && prev->next != node) {
        prev = prev->next;
    }
    if (prev == nullptr) return; // node not in list
    prev->next = node->next;
    if (node == m_tail) {
        m_tail = prev;
    }
    delete node;
}

void CarList::Clear() {
    // O(n)
    CarNode* node = m_head;
    while (node != nullptr) {
        CarNode* next = node->next;
        delete node;
        node = next;
    }
    m_head = nullptr;
    m_tail = nullptr;
}

void CarList::Reverse() {
    // O(n) time, O(1) extra space
    CarNode* prev = nullptr;
    CarNode* current = m_head;
    m_tail = m_head;
    while (current != nullptr) {
        CarNode* next = current->next;
        current->next = prev;
        prev = current;
        current = next;
    }
    m_head = prev;
}
