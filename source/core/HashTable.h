/**
 * @file HashTable.h
 * @brief Bảng băm tự cài đặt `HashTable<K, V, Hash>` (thay thế `std::unordered_map`).
 *
 * Vai trò trong kiến trúc dự án:
 * - Đóng vai trò chỉ mục tra cứu nhanh O(1) trung bình theo mã định danh (ID điện thoại, đơn hàng,
 *   khách hàng, nhân viên, hóa đơn, mã giảm giá, bảo hành...) trong các Repositories và Services.
 * - Cơ chế kỹ thuật nổi bật:
 *   + Hàm băm chuỗi DJB2 (`hash * 33 + c`, hạt giống 5381) phân bố khóa chuỗi đều.
 *   + Xử lý đụng độ bằng nối kết trực tiếp (Separate Chaining).
 *   + Tự động mở rộng bảng (`rehash`) khi hệ số tải vượt 0.75 theo quy tắc `capacity * 2 + 1`,
 *     tái liên kết trực tiếp các `HashNode*` hiện có mà KHÔNG cấp phát hay sao chép node mới.
 *   + Cài đặt đầy đủ Rule of Five (Copy/Move Constructor, Copy/Move Assignment, Destructor).
 */

#ifndef HASHTABLE_H
#define HASHTABLE_H

#include "Vector.h"
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>

// Hàm tử băm tổng quát cho các kiểu số nguyên / ép kiểu được sang unsigned long - O(1)
template <typename K>
struct HashFunction {
    unsigned long operator()(const K& key) const;
};

// Chuyên biệt hóa hàm băm cho std::string bằng thuật toán DJB2 - O(L) với L là độ dài chuỗi
template <>
struct HashFunction<std::string> {
    unsigned long operator()(const std::string& str) const;
};

// ================= CÀI ĐẶT HÀM BĂM =================

template <typename K>
inline unsigned long HashFunction<K>::operator()(const K& key) const {
    return static_cast<unsigned long>(key);
}

// Thuật toán băm chuỗi DJB2: hash = hash * 33 + c (khởi tạo 5381), phân bố đều và nhanh nhờ dịch bit - O(L)
inline unsigned long HashFunction<std::string>::operator()(const std::string& str) const {
    unsigned long hash = 5381;
    for (char c : str) {
        hash = ((hash << 5) + hash) + static_cast<unsigned char>(c);
    }
    return hash;
}

/**
 * @brief Bảng băm tổng quát ánh xạ khóa duy nhất `K` sang giá trị `V` bằng Separate Chaining.
 * @tparam K    Kiểu khóa (hỗ trợ `==` và hàm băm `Hash`).
 * @tparam V    Kiểu giá trị.
 * @tparam Hash Hàm tử băm (mặc định `HashFunction<K>`).
 *
 * Độ phức tạp (với N là số phần tử, M là số bucket `capacity`):
 * - `insert`, `getOrInsert`, `operator[]`, `find`, `contains`, `remove`: O(1) trung bình, O(N) xấu nhất.
 * - `rehash`, `clear`, `forEach`, `keys`, `values`, Copy Constructor/Assignment: O(N + M).
 * - Move Constructor/Assignment, `getSize`, `getCapacity`, `isEmpty`: O(1).
 */
template <typename K, typename V, typename Hash = HashFunction<K>>
class HashTable {
private:
    // Nút trong danh sách liên kết đơn của mỗi bucket (Separate Chaining)
    struct HashNode {
        K key;
        V value;
        HashNode* next;

        HashNode(const K& k, const V& v);
    };

    HashNode** table; // Mảng động các con trỏ đầu bucket
    int capacity;     // Số lượng bucket hiện tại (ưu tiên số lẻ để giảm đụng độ)
    int nodeCount;    // Tổng số cặp (key, value) đang lưu trữ
    Hash hasher;      // Đối tượng hàm băm

    int hashIndex(const K& key) const;    // Tính chỉ số bucket [0, capacity - 1] - O(1) (hoặc O(L) với chuỗi)
    void rehash(int targetCapacity = 0);  // Mở rộng mảng bucket và nối lại các node cũ không cấp phát mới - O(N + M)

public:
    HashTable(int initCapacity = 17);                  // Hàm dựng mặc định (17 bucket) - O(initCapacity)
    HashTable(const HashTable& other);                 // Copy Constructor sao chép sâu (Rule of Five) - O(N + M)
    HashTable(HashTable&& other) noexcept;             // Move Constructor chuyển quyền sở hữu (Rule of Five) - O(1)
    ~HashTable();                                      // Destructor giải phóng toàn bộ node và mảng bucket (Rule of Five) - O(N + M)

    HashTable& operator=(const HashTable& other);      // Toán tử gán sao chép sâu theo copy-and-move (Rule of Five) - O(N + M)
    HashTable& operator=(HashTable&& other) noexcept;  // Toán tử gán di chuyển (Rule of Five) - O(N cũ + M cũ)

    void reserve(int expectedCount);                   // Cấp phát trước bucket cho expectedCount phần tử (load factor <= 0.75) - O(N + M)
    void insert(const K& key, const V& value);         // Chèn mới hoặc cập nhật value nếu trùng khóa - O(1) trung bình
    V& getOrInsert(const K& key, const V& defaultValue = V()); // Trả tham chiếu tới value, tự chèn mặc định nếu chưa có - O(1) trung bình
    V& operator[](const K& key);                       // Toán tử truy xuất/chèn theo khóa - O(1) trung bình

    V* find(const K& key);                             // Tìm kiếm theo khóa (cho phép sửa value, trả nullptr nếu không thấy) - O(1) trung bình
    const V* find(const K& key) const;                 // Tìm kiếm theo khóa (chỉ đọc) - O(1) trung bình
    bool contains(const K& key) const;                 // Kiểm tra sự tồn tại của khóa - O(1) trung bình
    bool remove(const K& key);                         // Xóa nút theo khóa khỏi chuỗi bucket - O(1) trung bình
    void clear();                                      // Giải phóng toàn bộ HashNode (giữ nguyên mảng bucket) - O(N + M)

    template <typename Func>
    void forEach(Func fn) const;                       // Duyệt toàn bộ cặp (key, value) chỉ đọc - O(N + M)
    template <typename Func>
    void forEachMutable(Func fn);                      // Duyệt toàn bộ cặp (key, value) cho phép sửa value - O(N + M)

    Vector<K> keys() const;                            // Trích xuất toàn bộ danh sách khóa - O(N + M)
    Vector<V> values() const;                          // Trích xuất toàn bộ danh sách giá trị - O(N + M)

    int getSize() const;                               // Trả về số lượng phần tử hiện có - O(1)
    size_t size() const;                               // Trả về số lượng phần tử (tương thích size_t) - O(1)
    int getCapacity() const;                           // Trả về số lượng bucket hiện tại - O(1)
    bool isEmpty() const;                              // Kiểm tra bảng băm rỗng - O(1)
    bool empty() const;                                // Kiểm tra bảng băm rỗng (tương thích STL) - O(1)
};

// ================= CÀI ĐẶT PHƯƠNG THỨC HASHTABLE =================

template <typename K, typename V, typename Hash>
HashTable<K, V, Hash>::HashNode::HashNode(const K& k, const V& v)
    : key(k), value(v), next(nullptr) {}

// Ánh xạ giá trị băm về chỉ số bucket hợp lệ [0, capacity - 1] - O(1)
template <typename K, typename V, typename Hash>
int HashTable<K, V, Hash>::hashIndex(const K& key) const {
    if (capacity <= 0) return 0;
    return static_cast<int>(hasher(key) % static_cast<unsigned long>(capacity));
}

// Mở rộng mảng bucket và di chuyển trực tiếp con trỏ HashNode* sang bảng mới KHÔNG cấp phát node mới - O(N + M)
template <typename K, typename V, typename Hash>
void HashTable<K, V, Hash>::rehash(int targetCapacity) {
    int newCap = targetCapacity > 0 ? targetCapacity : (capacity > 0 ? capacity * 2 + 1 : 17);
    if (table != nullptr && newCap <= capacity) return;

    HashNode** newTable = new HashNode*[newCap]();
    if (table != nullptr) {
        // Băm lại từng node hiện có và nối vào đầu bucket mới (zero node allocation / zero Key-Value copy)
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

// Hàm dựng khởi tạo mảng bucket rỗng (khởi tạo nullptr bằng dấu ngoặc ()) - O(capacity)
template <typename K, typename V, typename Hash>
HashTable<K, V, Hash>::HashTable(int initCapacity)
    : capacity(initCapacity > 0 ? initCapacity : 17), nodeCount(0) {
    table = new HashNode*[capacity]();
}

// Copy Constructor (Rule of Five): tạo mảng bucket mới và chèn bản sao sâu từng cặp (k, v) - O(N + M)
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

// Move Constructor (Rule of Five): tiếp nhận toàn bộ mảng bucket từ other trong O(1)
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

// Destructor (Rule of Five): xóa toàn bộ HashNode rồi giải phóng mảng con trỏ bucket - O(N + M)
template <typename K, typename V, typename Hash>
HashTable<K, V, Hash>::~HashTable() {
    clear();
    delete[] table;
    table = nullptr;
    capacity = 0;
}

// Toán tử gán sao chép (Rule of Five): dùng copy-and-move đảm bảo an toàn ngoại lệ mạnh - O(N + M)
template <typename K, typename V, typename Hash>
HashTable<K, V, Hash>& HashTable<K, V, Hash>::operator=(const HashTable& other) {
    if (this != &other) {
        HashTable tmp(other);
        *this = std::move(tmp);
    }
    return *this;
}

// Toán tử gán di chuyển (Rule of Five): dọn vùng nhớ cũ rồi chuyển quyền sở hữu từ other - O(N cũ + M cũ)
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

// Dự trữ sẵn số bucket lẻ đủ lớn để chứa expectedCount phần tử không vượt ngưỡng load factor 0.75 - O(N + M)
template <typename K, typename V, typename Hash>
void HashTable<K, V, Hash>::reserve(int expectedCount) {
    if (expectedCount <= 0) return;
    int needed = static_cast<int>(static_cast<double>(expectedCount) / 0.75) + 1;
    if (table == nullptr || needed > capacity) {
        rehash(needed | 1);
    }
}

// Chèn mới hoặc ghi đè value theo khóa; tự động rehash khi hệ số tải > 0.75 - O(1) trung bình, O(N) khi rehash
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

    // Kiểm tra ngưỡng tải (Load Factor > 0.75) trước khi chèn node mới vào đầu danh sách bucket
    if (static_cast<double>(nodeCount + 1) / capacity > 0.75) {
        rehash(capacity * 2 + 1);
        index = hashIndex(key);
    }

    HashNode* newNode = new HashNode(key, value);
    newNode->next = table[index];
    table[index] = newNode;
    ++nodeCount;
}

// Tìm tham chiếu value theo khóa; nếu chưa tồn tại thì chèn defaultValue (tự rehash nếu tải > 0.75) - O(1) trung bình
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

// Truy xuất hoặc tự chèn phần tử mặc định theo khóa - O(1) trung bình
template <typename K, typename V, typename Hash>
V& HashTable<K, V, Hash>::operator[](const K& key) {
    return getOrInsert(key, V());
}

// Tìm kiếm theo khóa trong chuỗi xung đột của bucket tương ứng - O(1) trung bình, O(N) xấu nhất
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

// Tìm kiếm phiên bản chỉ đọc - O(1) trung bình, O(N) xấu nhất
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

// Kiểm tra khóa có trong bảng băm không - O(1) trung bình
template <typename K, typename V, typename Hash>
bool HashTable<K, V, Hash>::contains(const K& key) const {
    return find(key) != nullptr;
}

// Xóa nút khớp khóa trong danh sách liên kết của bucket (trả true nếu tìm thấy) - O(1) trung bình, O(N) xấu nhất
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

// Xóa sạch toàn bộ các nút trên mọi bucket (giữ nguyên mảng bucket để tái sử dụng) - O(N + M)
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

// Duyệt toàn bộ các bucket và gọi fn(key, value) chỉ đọc - O(N + M)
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

// Duyệt toàn bộ các bucket và gọi fn(key, value) cho phép sửa value tại chỗ - O(N + M)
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

// Gom toàn bộ khóa thành Vector<K> - O(N + M)
template <typename K, typename V, typename Hash>
Vector<K> HashTable<K, V, Hash>::keys() const {
    Vector<K> result(nodeCount > 0 ? nodeCount : 8);
    forEach([&](const K& k, const V&) {
        result.push_back(k);
    });
    return result;
}

// Gom toàn bộ giá trị thành Vector<V> - O(N + M)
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
