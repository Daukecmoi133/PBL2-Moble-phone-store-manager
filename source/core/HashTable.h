#ifndef HASHTABLE_H
#define HASHTABLE_H

#include "Vector.h"
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>

// Hàm băm mặc định cho int và std::string - overloading
template <typename K>
struct HashFunction {
    unsigned long operator()(const K& key) const;
};

template <>
struct HashFunction<std::string> {
    unsigned long operator()(const std::string& str) const;
};

// ================= IMPLEMENTATION =================

template <typename K>
inline unsigned long HashFunction<K>::operator()(const K& key) const {
    return static_cast<unsigned long>(key);
}

inline unsigned long HashFunction<std::string>::operator()(const std::string& str) const {
    // Thuật toán băm chuỗi DJB2
    unsigned long hash = 5381;
    for (char c : str) {
        hash = ((hash << 5) + hash) + static_cast<unsigned char>(c);
    }
    return hash;
}

// Template : dùng để tái sử dụng cho nhiều kiểu dữ liệu khác nhau
template <typename K, typename V, typename Hash = HashFunction<K>>
class HashTable {
private:
    struct HashNode {
        K key;
        V value;
        HashNode* next;

        HashNode(const K& k, const V& v);
    };

    HashNode** table;
    int capacity;
    int nodeCount;
    Hash hasher;

    int hashIndex(const K& key) const;
    void rehash(int targetCapacity = 0);

public:
    HashTable(int initCapacity = 17); // Hàm dựng
    HashTable(const HashTable& other); // Hàm sao chép sâu
    HashTable(HashTable&& other) noexcept; // Hàm di chuyển vùng nhớ
    ~HashTable(); // Hàm hủy

    HashTable& operator=(const HashTable& other); // Toán tử gán sao chép sâu
    HashTable& operator=(HashTable&& other) noexcept; // Toán tử gán di chuyển

    void reserve(int expectedCount); // Cấp phát trước bucket theo số lượng phần tử dự kiến
    void insert(const K& key, const V& value); // Hàm chèn hoặc cập nhật giá trị theo khóa
    V& getOrInsert(const K& key, const V& defaultValue = V()); // Trả về tham chiếu tới value, tự tạo nếu chưa có
    V& operator[](const K& key); // Toán tử truy xuất/chèn theo khóa

    V* find(const K& key); // Tìm kiếm theo key - cho phép sửa value
    const V* find(const K& key) const; // Tìm kiếm theo key - chỉ đọc
    bool contains(const K& key) const; // Kiểm tra sự tồn tại của key
    bool remove(const K& key); // Xóa Node theo key khỏi HashTable
    void clear(); // Giải phóng toàn bộ HashTable

    template <typename Func>
    void forEach(Func fn) const; // Duyệt toàn bộ (key, value) chỉ đọc
    template <typename Func>
    void forEachMutable(Func fn); // Duyệt toàn bộ (key, value) cho phép sửa value

    Vector<K> keys() const; // Trả về danh sách các key
    Vector<V> values() const; // Trả về danh sách các value

    int getSize() const; // Trả về số lượng Node hiện có trong HashTable
    size_t size() const; // Tương thích size_t
    int getCapacity() const; // Trả về sức chứa (số bucket) của HashTable
    bool isEmpty() const; // Kiểm tra bảng băm có rỗng không
    bool empty() const;
};

// ================= IMPLEMENTATION HASHTABLE =================

template <typename K, typename V, typename Hash>
HashTable<K, V, Hash>::HashNode::HashNode(const K& k, const V& v)
    : key(k), value(v), next(nullptr) {}

template <typename K, typename V, typename Hash>
int HashTable<K, V, Hash>::hashIndex(const K& key) const {
    if (capacity <= 0) return 0;
    return static_cast<int>(hasher(key) % static_cast<unsigned long>(capacity));
}

template <typename K, typename V, typename Hash>
void HashTable<K, V, Hash>::rehash(int targetCapacity) {
    int newCap = targetCapacity > 0 ? targetCapacity : (capacity > 0 ? capacity * 2 + 1 : 17);
    if (table != nullptr && newCap <= capacity) return;

    HashNode** newTable = new HashNode*[newCap]();
    if (table != nullptr) {
        for (int i = 0; i < capacity; ++i) {
            HashNode* curr = table[i];
            while (curr != nullptr) {
                HashNode* nextNode = curr->next;
                int newIdx = static_cast<int>(hasher(curr->key) % static_cast<unsigned long>(newCap));
                curr->next = newTable[newIdx];
                newTable[newIdx] = curr;
                curr = nextNode;
            }
        }
        delete[] table;
    }
    table = newTable;
    capacity = newCap;
}

template <typename K, typename V, typename Hash>
HashTable<K, V, Hash>::HashTable(int initCapacity)
    : capacity(initCapacity > 0 ? initCapacity : 17), nodeCount(0) {
    table = new HashNode*[capacity]();
}

template <typename K, typename V, typename Hash>
HashTable<K, V, Hash>::HashTable(const HashTable& other)
    : table(nullptr),
      capacity(other.capacity > 0 ? other.capacity : 17),
      nodeCount(0),
      hasher(other.hasher) {
    table = new HashNode*[capacity]();
    other.forEach([this](const K& k, const V& v) {
        insert(k, v);
    });
}

template <typename K, typename V, typename Hash>
HashTable<K, V, Hash>::HashTable(HashTable&& other) noexcept
    : table(other.table),
      capacity(other.capacity),
      nodeCount(other.nodeCount),
      hasher(std::move(other.hasher)) {
    other.table = nullptr;
    other.capacity = 0;
    other.nodeCount = 0;
}

template <typename K, typename V, typename Hash>
HashTable<K, V, Hash>::~HashTable() {
    clear();
    delete[] table;
    table = nullptr;
    capacity = 0;
}

template <typename K, typename V, typename Hash>
HashTable<K, V, Hash>& HashTable<K, V, Hash>::operator=(const HashTable& other) {
    if (this != &other) {
        HashTable tmp(other);
        *this = std::move(tmp);
    }
    return *this;
}

template <typename K, typename V, typename Hash>
HashTable<K, V, Hash>& HashTable<K, V, Hash>::operator=(HashTable&& other) noexcept {
    if (this != &other) {
        clear();
        delete[] table;
        table = other.table;
        capacity = other.capacity;
        nodeCount = other.nodeCount;
        hasher = std::move(other.hasher);

        other.table = nullptr;
        other.capacity = 0;
        other.nodeCount = 0;
    }
    return *this;
}

template <typename K, typename V, typename Hash>
void HashTable<K, V, Hash>::reserve(int expectedCount) {
    if (expectedCount <= 0) return;
    int needed = static_cast<int>(static_cast<double>(expectedCount) / 0.75) + 1;
    if (table == nullptr || needed > capacity) {
        rehash(needed | 1);
    }
}

template <typename K, typename V, typename Hash>
void HashTable<K, V, Hash>::insert(const K& key, const V& value) {
    if (table == nullptr || capacity <= 0) {
        rehash(17);
    }

    int index = hashIndex(key);
    HashNode* curr = table[index];
    while (curr != nullptr) {
        if (curr->key == key) {
            curr->value = value;
            return;
        }
        curr = curr->next;
    }

    if (static_cast<double>(nodeCount + 1) / capacity > 0.75) {
        rehash(capacity * 2 + 1);
        index = hashIndex(key);
    }

    HashNode* newNode = new HashNode(key, value);
    newNode->next = table[index];
    table[index] = newNode;
    ++nodeCount;
}

template <typename K, typename V, typename Hash>
V& HashTable<K, V, Hash>::getOrInsert(const K& key, const V& defaultValue) {
    if (table == nullptr || capacity <= 0) {
        rehash(17);
    }

    int index = hashIndex(key);
    HashNode* curr = table[index];
    while (curr != nullptr) {
        if (curr->key == key) {
            return curr->value;
        }
        curr = curr->next;
    }

    if (static_cast<double>(nodeCount + 1) / capacity > 0.75) {
        rehash(capacity * 2 + 1);
        index = hashIndex(key);
    }

    HashNode* newNode = new HashNode(key, defaultValue);
    newNode->next = table[index];
    table[index] = newNode;
    ++nodeCount;
    return newNode->value;
}

template <typename K, typename V, typename Hash>
V& HashTable<K, V, Hash>::operator[](const K& key) {
    return getOrInsert(key, V());
}

template <typename K, typename V, typename Hash>
V* HashTable<K, V, Hash>::find(const K& key) {
    if (table == nullptr || capacity <= 0) return nullptr;
    int index = hashIndex(key);
    HashNode* curr = table[index];

    while (curr != nullptr) {
        if (curr->key == key) {
            return &(curr->value);
        }
        curr = curr->next;
    }
    return nullptr;
}

template <typename K, typename V, typename Hash>
const V* HashTable<K, V, Hash>::find(const K& key) const {
    if (table == nullptr || capacity <= 0) return nullptr;
    int index = hashIndex(key);
    HashNode* curr = table[index];

    while (curr != nullptr) {
        if (curr->key == key) {
            return &(curr->value);
        }
        curr = curr->next;
    }
    return nullptr;
}

template <typename K, typename V, typename Hash>
bool HashTable<K, V, Hash>::contains(const K& key) const {
    return find(key) != nullptr;
}

template <typename K, typename V, typename Hash>
bool HashTable<K, V, Hash>::remove(const K& key) {
    if (table == nullptr || capacity <= 0) return false;
    int index = hashIndex(key);
    HashNode* curr = table[index];
    HashNode* prev = nullptr;

    while (curr != nullptr) {
        if (curr->key == key) {
            if (prev == nullptr) {
                table[index] = curr->next;
            } else {
                prev->next = curr->next;
            }
            delete curr;
            --nodeCount;
            return true;
        }
        prev = curr;
        curr = curr->next;
    }
    return false;
}

template <typename K, typename V, typename Hash>
void HashTable<K, V, Hash>::clear() {
    if (table != nullptr) {
        for (int i = 0; i < capacity; ++i) {
            HashNode* curr = table[i];
            while (curr != nullptr) {
                HashNode* temp = curr;
                curr = curr->next;
                delete temp;
            }
            table[i] = nullptr;
        }
    }
    nodeCount = 0;
}

template <typename K, typename V, typename Hash>
template <typename Func>
void HashTable<K, V, Hash>::forEach(Func fn) const {
    if (table == nullptr || capacity <= 0) return;
    for (int i = 0; i < capacity; ++i) {
        HashNode* curr = table[i];
        while (curr != nullptr) {
            fn(curr->key, curr->value);
            curr = curr->next;
        }
    }
}

template <typename K, typename V, typename Hash>
template <typename Func>
void HashTable<K, V, Hash>::forEachMutable(Func fn) {
    if (table == nullptr || capacity <= 0) return;
    for (int i = 0; i < capacity; ++i) {
        HashNode* curr = table[i];
        while (curr != nullptr) {
            fn(curr->key, curr->value);
            curr = curr->next;
        }
    }
}

template <typename K, typename V, typename Hash>
Vector<K> HashTable<K, V, Hash>::keys() const {
    Vector<K> result(nodeCount > 0 ? nodeCount : 8);
    forEach([&](const K& k, const V&) {
        result.push_back(k);
    });
    return result;
}

template <typename K, typename V, typename Hash>
Vector<V> HashTable<K, V, Hash>::values() const {
    Vector<V> result(nodeCount > 0 ? nodeCount : 8);
    forEach([&](const K&, const V& v) {
        result.push_back(v);
    });
    return result;
}

template <typename K, typename V, typename Hash>
int HashTable<K, V, Hash>::getSize() const {
    return nodeCount;
}

template <typename K, typename V, typename Hash>
size_t HashTable<K, V, Hash>::size() const {
    return static_cast<size_t>(nodeCount);
}

template <typename K, typename V, typename Hash>
int HashTable<K, V, Hash>::getCapacity() const {
    return capacity;
}

template <typename K, typename V, typename Hash>
bool HashTable<K, V, Hash>::isEmpty() const {
    return nodeCount == 0;
}

template <typename K, typename V, typename Hash>
bool HashTable<K, V, Hash>::empty() const {
    return nodeCount == 0;
}

#endif // HASHTABLE_H
