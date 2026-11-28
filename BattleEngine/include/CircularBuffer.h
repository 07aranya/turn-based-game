#ifndef CIRCULAR_BUFFER_H
#define CIRCULAR_BUFFER_H

#include <array>
#include <cstddef>
#include <numeric>
#include <stdexcept>
#include <vector>

// Fixed-capacity Ring Buffer (Circular Buffer)
// Demonstrates:
// - O(1) push and pop without reallocating dynamic heap memory
// - Wrapping index arithmetic: head = (head + 1) % Capacity
// - Rolling calculations (Moving Average DPS / Combat Momentum tracking)
template <typename T, std::size_t Capacity>
class CircularBuffer {
    static_assert(Capacity > 0, "Capacity must be greater than 0");

private:
    std::array<T, Capacity> buffer;
    std::size_t head = 0;   // Index where next element will be written
    std::size_t count = 0;  // Current number of elements stored

public:
    CircularBuffer() = default;

    // Push new element, overwriting the oldest if full
    void push(const T& item) {
        buffer[head] = item;
        head = (head + 1) % Capacity;
        if (count < Capacity) {
            count++;
        }
    }

    std::size_t size() const { return count; }
    constexpr std::size_t capacity() const { return Capacity; }
    bool empty() const { return count == 0; }
    bool full() const { return count == Capacity; }

    void clear() {
        head = 0;
        count = 0;
    }

    // Access elements in FIFO order: 0 is oldest, count - 1 is newest
    const T& operator[](std::size_t index) const {
        if (index >= count) {
            throw std::out_of_range("CircularBuffer index out of range");
        }
        std::size_t start = (head + Capacity - count) % Capacity;
        return buffer[(start + index) % Capacity];
    }

    // Get the most recently added item
    const T& latest() const {
        if (empty()) {
            throw std::runtime_error("CircularBuffer is empty");
        }
        std::size_t lastIdx = (head + Capacity - 1) % Capacity;
        return buffer[lastIdx];
    }

    // Calculate sum of numeric items
    T sum() const {
        T total{};
        for (std::size_t i = 0; i < count; ++i) {
            total += (*this)[i];
        }
        return total;
    }

    // Calculate moving average
    float average() const {
        if (empty()) return 0.f;
        return static_cast<float>(sum()) / static_cast<float>(count);
    }

    // Convert contents to standard vector in oldest-to-newest order
    std::vector<T> toVector() const {
        std::vector<T> result;
        result.reserve(count);
        for (std::size_t i = 0; i < count; ++i) {
            result.push_back((*this)[i]);
        }
        return result;
    }
};

#endif // CIRCULAR_BUFFER_H
