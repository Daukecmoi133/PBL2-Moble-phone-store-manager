/**
 * @file HashSet.h
 * @brief Cấu trúc dữ liệu tập hợp khóa duy nhất `HashSet<K>` tự cài đặt (thay thế `std::unordered_set`).
 *
 * Vai trò trong kiến trúc dự án:
 * - Cung cấp tập hợp kiểm tra trùng lặp, lọc mã duy nhất và đánh dấu đã duyệt trong O(1) trung bình.
 * - Cài đặt theo mẫu Adapter bao bọc `HashTable<K, bool, Hash>`, kế thừa tự động cơ chế băm DJB2,
 *   xử lý xung đột Separate Chaining, rehash động (load factor > 0.75) và Rule of Five.
 */

#ifndef HASHSET_H
#define HASHSET_H

#include "HashTable.h"
#include "Vector.h"

/**
 * @brief Tập hợp lưu trữ các khóa duy nhất với thời gian tra cứu/chèn/xóa trung bình O(1).
 * @tparam K    Kiểu khóa (hỗ trợ so sánh `==` và băm được).
 * @tparam Hash Hàm tử băm, mặc định `HashFunction<K>`.
 */
template <typename K, typename Hash = HashFunction<K>>
class HashSet {
private:
    HashTable<K, bool, Hash> table; // Bảng băm nền lưu khóa với giá trị cờ bool

public:
    // Khởi tạo tập hợp rỗng với số bucket ban đầu initCapacity - O(initCapacity)
    HashSet(int initCapacity = 17) : table(initCapacity) {}

    // Khởi tạo tập hợp từ danh sách phần tử có sẵn, tự loại bỏ trùng lặp - O(N) trung bình
    explicit HashSet(const Vector<K>& items) : table(items.getSize() > 12 ? items.getSize() * 2 + 1 : 17) {
        for (int i = 0; i < items.getSize(); ++i) {
            insert(items[i]);
        }
    }

    // Cấp phát trước số bucket phù hợp cho expectedCount phần tử để giảm rehash - O(N + M)
    void reserve(int expectedCount) {
        table.reserve(expectedCount);
    }

    // Chèn khóa vào tập hợp (không tạo trùng lặp nếu khóa đã tồn tại) - O(1) trung bình, O(N) xấu nhất
    void insert(const K& key) {
        table.insert(key, true);
    }

    // Xóa khóa khỏi tập hợp (trả về true nếu tồn tại) - O(1) trung bình, O(N) xấu nhất
    bool remove(const K& key) {
        return table.remove(key);
    }

    // Bí danh tương thích STL của remove() - O(1) trung bình
    bool erase(const K& key) {
        return table.remove(key);
    }

    // Kiểm tra khóa có thuộc tập hợp hay không - O(1) trung bình, O(N) xấu nhất
    bool contains(const K& key) const {
        return table.contains(key);
    }

    // Trả về 1 nếu khóa tồn tại và 0 nếu không (tương thích STL) - O(1) trung bình
    int count(const K& key) const {
        return table.contains(key) ? 1 : 0;
    }

    // Xóa toàn bộ phần tử trong tập hợp - O(N + M) với M là số bucket
    void clear() {
        table.clear();
    }

    // Trả về số lượng khóa duy nhất hiện có - O(1)
    int getSize() const {
        return table.getSize();
    }

    // Trả về số lượng khóa (tương thích size_t) - O(1)
    size_t size() const {
        return table.size();
    }

    // Kiểm tra tập hợp rỗng - O(1)
    bool isEmpty() const {
        return table.isEmpty();
    }

    // Kiểm tra tập hợp rỗng (tương thích STL) - O(1)
    bool empty() const {
        return table.empty();
    }

    // Xuất toàn bộ các khóa ra Vector<K> (không đảm bảo thứ tự) - O(N + M)
    Vector<K> toVector() const {
        return table.keys();
    }

    // Duyệt qua từng khóa trong tập hợp và áp dụng hàm gọi lại fn(key) - O(N + M)
    template <typename Func>
    void forEach(Func fn) const {
        table.forEach([&](const K& k, const bool&) {
            fn(k);
        });
    }
};

#endif // HASHSET_H
