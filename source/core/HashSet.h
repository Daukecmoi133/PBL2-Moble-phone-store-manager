#ifndef HASHSET_H
#define HASHSET_H

#include "HashTable.h"
#include "Vector.h"

// Tập hợp khóa duy nhất tự cài đặt trên nền HashTable (O(1) trung bình)
template <typename K, typename Hash = HashFunction<K>>
class HashSet {
private:
    HashTable<K, bool, Hash> table;

public:
    HashSet(int initCapacity = 17) : table(initCapacity) {}

    explicit HashSet(const Vector<K>& items) : table(items.getSize() > 12 ? items.getSize() * 2 + 1 : 17) {
        for (int i = 0; i < items.getSize(); ++i) {
            insert(items[i]);
        }
    }

    void reserve(int expectedCount) {
        table.reserve(expectedCount);
    }

    void insert(const K& key) {
        table.insert(key, true);
    }

    bool remove(const K& key) {
        return table.remove(key);
    }

    bool erase(const K& key) {
        return table.remove(key);
    }

    bool contains(const K& key) const {
        return table.contains(key);
    }

    int count(const K& key) const {
        return table.contains(key) ? 1 : 0;
    }

    void clear() {
        table.clear();
    }

    int getSize() const {
        return table.getSize();
    }

    size_t size() const {
        return table.size();
    }

    bool isEmpty() const {
        return table.isEmpty();
    }

    bool empty() const {
        return table.empty();
    }

    Vector<K> toVector() const {
        return table.keys();
    }

    template <typename Func>
    void forEach(Func fn) const {
        table.forEach([&](const K& k, const bool&) {
            fn(k);
        });
    }
};

#endif // HASHSET_H
