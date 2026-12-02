#pragma once

#include <vector>
#include <functional>

// Min-heap backed by a std::vector (binary heap).
// Template parameter T is the element type; Compare defines ordering
// (default std::less<T> => smallest element at top).
// Complexity:
//   Push   : O(log n)
//   Pop    : O(log n)
//   Top    : O(1)
//   Empty  : O(1)
//   Size   : O(1)
//   Clear  : O(n)
//   Heapify: O(n)
template <typename T, typename Compare = std::less<T>>
class Heap {
public:
    Heap() = default;

    // O(log n) - insert element
    void Push(const T& value) {
        m_data.push_back(value);
        SiftUp(static_cast<int>(m_data.size()) - 1);
    }

    // O(log n) - remove top element
    void Pop() {
        if (m_data.empty()) return;
        m_data[0] = m_data.back();
        m_data.pop_back();
        if (!m_data.empty()) SiftDown(0);
    }

    // O(1) - top (min) element
    T& Top() { return m_data.front(); }
    const T& Top() const { return m_data.front(); }

    // O(1)
    bool Empty() const { return m_data.empty(); }

    // O(1)
    int Size() const { return static_cast<int>(m_data.size()); }

    // O(n) - remove all elements
    void Clear() { m_data.clear(); }

    // O(n) - rebuild heap property from arbitrary array contents
    void Heapify() {
        for (int i = (static_cast<int>(m_data.size()) / 2) - 1; i >= 0; --i)
            SiftDown(i);
    }

    // O(n) - scan internal storage with a predicate; returns matches
    template <typename Predicate>
    std::vector<T> FindAll(Predicate pred) const {
        std::vector<T> result;
        result.reserve(m_data.size());
        for (const auto& item : m_data) {
            if (pred(item)) result.push_back(item);
        }
        return result;
    }

    // O(1) - direct read-only access to internal storage (for bulk operations)
    const std::vector<T>& Data() const { return m_data; }

private:
    std::vector<T> m_data;

    void SiftUp(int i) {
        while (i > 0) {
            int parent = (i - 1) / 2;
            if (Compare()(m_data[i], m_data[parent])) {
                std::swap(m_data[i], m_data[parent]);
                i = parent;
            } else {
                break;
            }
        }
    }

    void SiftDown(int i) {
        int n = static_cast<int>(m_data.size());
        while (true) {
            int smallest = i;
            int left = 2 * i + 1;
            int right = 2 * i + 2;
            if (left < n && Compare()(m_data[left], m_data[smallest]))
                smallest = left;
            if (right < n && Compare()(m_data[right], m_data[smallest]))
                smallest = right;
            if (smallest == i) break;
            std::swap(m_data[i], m_data[smallest]);
            i = smallest;
        }
    }
};
