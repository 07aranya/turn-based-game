#ifndef CUSTOM_HASH_MAP_H
#define CUSTOM_HASH_MAP_H

#include <cstddef>
#include <functional>
#include <initializer_list>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

// Custom Templated Hash Table using Separate Chaining.
// Demonstrates:
// - Hash functions (std::hash wrapper with custom modulo)
// - Dynamic array of singly-linked bucket chains
// - Load factor monitoring (rehash when load_factor > 0.75)
// - Dynamic table resizing to prime-ish capacities
template <typename Key, typename Value, typename Hash = std::hash<Key>>
class CustomHashMap {
private:
    struct HashNode {
        Key key;
        Value value;
        HashNode* next;

        HashNode(const Key& k, const Value& v) : key(k), value(v), next(nullptr) {}
    };

    std::vector<HashNode*> buckets;
    std::size_t numElements;
    float maxLoadFactor;
    Hash hashFunc;

    static constexpr std::size_t DEFAULT_CAPACITY = 16;
    static constexpr float DEFAULT_MAX_LOAD = 0.75f;

    std::size_t getBucketIndex(const Key& key, std::size_t capacity) const {
        return hashFunc(key) % capacity;
    }

    void rehash(std::size_t newCapacity) {
        std::vector<HashNode*> newBuckets(newCapacity, nullptr);

        for (std::size_t i = 0; i < buckets.size(); ++i) {
            HashNode* curr = buckets[i];
            while (curr != nullptr) {
                HashNode* nextNode = curr->next;
                std::size_t newIdx = hashFunc(curr->key) % newCapacity;

                curr->next = newBuckets[newIdx];
                newBuckets[newIdx] = curr;

                curr = nextNode;
            }
        }
        buckets = std::move(newBuckets);
    }

public:
    explicit CustomHashMap(std::size_t initialCapacity = DEFAULT_CAPACITY,
                           float maxLoad = DEFAULT_MAX_LOAD)
        : buckets(initialCapacity, nullptr), numElements(0), maxLoadFactor(maxLoad) {}

    CustomHashMap(const CustomHashMap& other)
        : buckets(other.buckets.size(), nullptr), numElements(0), maxLoadFactor(other.maxLoadFactor) {
        for (std::size_t i = 0; i < other.buckets.size(); ++i) {
            HashNode* curr = other.buckets[i];
            while (curr != nullptr) {
                insert(curr->key, curr->value);
                curr = curr->next;
            }
        }
    }

    CustomHashMap& operator=(const CustomHashMap& other) {
        if (this != &other) {
            clear();
            buckets.resize(other.buckets.size(), nullptr);
            for (std::size_t i = 0; i < other.buckets.size(); ++i) {
                HashNode* curr = other.buckets[i];
                while (curr != nullptr) {
                    insert(curr->key, curr->value);
                    curr = curr->next;
                }
            }
        }
        return *this;
    }

    CustomHashMap(CustomHashMap&& other) noexcept
        : buckets(std::move(other.buckets)),
          numElements(other.numElements),
          maxLoadFactor(other.maxLoadFactor) {
        other.numElements = 0;
    }

    CustomHashMap& operator=(CustomHashMap&& other) noexcept {
        if (this != &other) {
            clear();
            buckets = std::move(other.buckets);
            numElements = other.numElements;
            maxLoadFactor = other.maxLoadFactor;
            other.numElements = 0;
        }
        return *this;
    }

    ~CustomHashMap() {
        clear();
    }

    void insert(const Key& key, const Value& value) {
        if (static_cast<float>(numElements + 1) / static_cast<float>(buckets.size()) > maxLoadFactor) {
            rehash(buckets.size() * 2 + 1);
        }

        std::size_t idx = getBucketIndex(key, buckets.size());
        HashNode* curr = buckets[idx];

        while (curr != nullptr) {
            if (curr->key == key) {
                curr->value = value;
                return;
            }
            curr = curr->next;
        }

        HashNode* newNode = new HashNode(key, value);
        newNode->next = buckets[idx];
        buckets[idx] = newNode;
        numElements++;
    }

    bool find(const Key& key, Value& outValue) const {
        std::size_t idx = getBucketIndex(key, buckets.size());
        HashNode* curr = buckets[idx];

        while (curr != nullptr) {
            if (curr->key == key) {
                outValue = curr->value;
                return true;
            }
            curr = curr->next;
        }
        return false;
    }

    const Value* get(const Key& key) const {
        std::size_t idx = getBucketIndex(key, buckets.size());
        HashNode* curr = buckets[idx];

        while (curr != nullptr) {
            if (curr->key == key) return &curr->value;
            curr = curr->next;
        }
        return nullptr;
    }

    Value* get(const Key& key) {
        std::size_t idx = getBucketIndex(key, buckets.size());
        HashNode* curr = buckets[idx];

        while (curr != nullptr) {
            if (curr->key == key) return &curr->value;
            curr = curr->next;
        }
        return nullptr;
    }

    Value& operator[](const Key& key) {
        std::size_t idx = getBucketIndex(key, buckets.size());
        HashNode* curr = buckets[idx];

        while (curr != nullptr) {
            if (curr->key == key) return curr->value;
            curr = curr->next;
        }

        insert(key, Value{});
        return *get(key);
    }

    bool erase(const Key& key) {
        std::size_t idx = getBucketIndex(key, buckets.size());
        HashNode* curr = buckets[idx];
        HashNode* prev = nullptr;

        while (curr != nullptr) {
            if (curr->key == key) {
                if (prev == nullptr) {
                    buckets[idx] = curr->next;
                } else {
                    prev->next = curr->next;
                }
                delete curr;
                numElements--;
                return true;
            }
            prev = curr;
            curr = curr->next;
        }
        return false;
    }

    bool contains(const Key& key) const {
        return get(key) != nullptr;
    }

    std::size_t size() const { return numElements; }
    bool empty() const { return numElements == 0; }
    std::size_t bucketCount() const { return buckets.size(); }
    float loadFactor() const {
        return static_cast<float>(numElements) / static_cast<float>(buckets.size());
    }

    void clear() {
        for (std::size_t i = 0; i < buckets.size(); ++i) {
            HashNode* curr = buckets[i];
            while (curr != nullptr) {
                HashNode* nextNode = curr->next;
                delete curr;
                curr = nextNode;
            }
            buckets[i] = nullptr;
        }
        numElements = 0;
    }

    std::vector<std::pair<Key, Value>> entries() const {
        std::vector<std::pair<Key, Value>> result;
        result.reserve(numElements);
        for (std::size_t i = 0; i < buckets.size(); ++i) {
            HashNode* curr = buckets[i];
            while (curr != nullptr) {
                result.emplace_back(curr->key, curr->value);
                curr = curr->next;
            }
        }
        return result;
    }
};

#endif // CUSTOM_HASH_MAP_H
