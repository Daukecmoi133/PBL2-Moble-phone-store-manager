/**
 * @file BST.h
 * @brief Cây nhị phân tìm kiếm cơ bản (Binary Search Tree — phiên bản cũ/lịch sử).
 *
 * Lưu ý kiến trúc dự án:
 * - Đây là tệp bản cũ giữ lại để đối chiếu tiến hóa cấu trúc dữ liệu trong đồ án.
 * - Do BST thường không tự cân bằng, độ phức tạp tìm kiếm/chèn/xóa có thể suy biến về O(N)
 *   khi dữ liệu chèn vào theo thứ tự tăng/giảm dần (cây lệch như danh sách liên kết).
 * - Hệ thống hiện tại đã nâng cấp và sử dụng cây cân bằng tự động `AVL.h` cùng các template
 *   chuẩn hóa trong `source/core/` (đảm bảo O(log N) trong mọi trường hợp).
 */

#ifndef BST_H
#define BST_H

#include "Vector.h"
#include <iostream>


/**
 * @brief Cây nhị phân tìm kiếm (BST) ánh xạ cặp khóa-giá trị `(Key, Value)`.
 * @tparam Key   Kiểu khóa so sánh được (`<`, `>`, `<=`, `==`).
 * @tparam Value Kiểu giá trị lưu trữ tương ứng với khóa.
 *
 * Độ phức tạp (với h là chiều cao cây; trung bình h = O(log N), xấu nhất h = O(N)):
 * - `insert`, `search`, `remove`: O(h).
 * - `toSortedVector`, `clear`: O(N).
 * - `findRange`: O(h + K) với K là số phần tử nằm trong khoảng `[minKey, maxKey]`.
 */
template <typename Key, typename Value> class BST {
private:
  // Cấu trúc nút lá/trong của cây BST
  struct BSTNode {
    Key key;
    Value value;
    BSTNode *left;
    BSTNode *right;

    BSTNode(const Key &k, const Value &v);
  };

  BSTNode *root; // Con trỏ gốc cây
  int size;      // Tổng số nút hiện có trên cây

  // Đệ quy chèn hoặc cập nhật giá trị theo khóa - O(h)
  BSTNode *insertHelper(
      BSTNode *node, const Key &key,
      const Value &value);
  // Tìm nút có khóa nhỏ nhất trong cây con (đi hết sang trái) - O(h)
  BSTNode *findMin(BSTNode *node) const;
  // Đệ quy xóa nút theo khóa (xử lý 3 trường hợp: 0, 1 hoặc 2 con) - O(h)
  BSTNode *
  removeHelper(BSTNode *node, const Key &key,
               bool &removed);
  // Duyệt trung thứ tự (LNR) để gom toàn bộ Value theo thứ tự khóa tăng dần - O(N)
  void inOrderHelper(BSTNode *node, Vector<Value> &result)
      const;
  // Duyệt trung thứ tự có cắt tỉa nhánh ngoài đoạn [minKey, maxKey] - O(h + K)
  void rangeHelper(BSTNode *node, const Key &minKey, const Key &maxKey,
                   Vector<Value> &result)
      const;
  // Duyệt hậu thứ tự (LRN) để giải phóng an toàn toàn bộ cây con - O(N)
  void clearHelper(BSTNode *node);

public:
  BST();  // Hàm dựng cây rỗng - O(1)
  ~BST(); // Hàm hủy giải phóng toàn bộ các nút - O(N)

  // Cấm sao chép nông (shallow copy) mặc định nhằm tránh chia sẻ con trỏ và lỗi double-free
  BST(const BST &) = delete;
  BST &operator=(const BST &) = delete;

  void insert(const Key &key,
              const Value &value); // Chèn mới hoặc ghi đè giá trị nếu trùng khóa - O(h)
  Value *search(const Key &key);   // Tìm kiếm lặp theo khóa (cho phép sửa Value) - O(h)
  const Value *
  search(const Key &key) const; // Tìm kiếm lặp theo khóa (chỉ đọc) - O(h)
  bool remove(const Key &key);  // Xóa nút theo khóa (trả về true nếu tồn tại) - O(h)
  Vector<Value> toSortedVector()
      const; // Trả về Vector các Value đã sắp tăng dần theo Key - O(N)
  Vector<Value> findRange(const Key &minKey, const Key &maxKey)
      const;    // Truy vấn các Value có khóa thuộc đoạn [minKey, maxKey] - O(h + K)
  void clear(); // Xóa toàn bộ cây - O(N)

  int getSize() const;  // Trả về số lượng nút hiện có - O(1)
  bool isEmpty() const; // Kiểm tra cây rỗng - O(1)
};

// ================= CÀI ĐẶT PHƯƠNG THỨC =================

// Khởi tạo nút BST mới không có con - O(1)
template <typename Key,
          typename Value>
BST<Key, Value>::BSTNode::BSTNode(const Key &k,
                                  const Value &v)
    : key(k), value(v), left(nullptr), right(nullptr) {}

// Đệ quy tìm vị trí thích hợp để chèn nút mới hoặc cập nhật giá trị nếu trùng khóa - O(h)
template <typename Key, typename Value>
typename BST<Key, Value>::BSTNode *
BST<Key, Value>::insertHelper(BSTNode *node, const Key &key,
                              const Value &value) {

  if (node == nullptr) {
    ++size;
    return new BSTNode(key, value);
  }
  if (key < node->key) {
    node->left = insertHelper(node->left, key, value);
  } else if (key > node->key) {
    node->right = insertHelper(node->right, key, value);
  } else {
    // Khóa đã tồn tại: cập nhật đè giá trị mới
    node->value = value;
  }
  return node;
}

// Tìm nút cực trái (khóa nhỏ nhất) làm phần tử kế cận trung thứ tự (in-order successor) - O(h)
template <typename Key, typename Value>
typename BST<Key, Value>::BSTNode *
BST<Key, Value>::findMin(BSTNode *node) const {
  while (node && node->left != nullptr) {
    node = node->left;
  }
  return node;
}

// Đệ quy xóa nút có khóa key khỏi cây con - O(h)
template <typename Key, typename Value>
typename BST<Key, Value>::BSTNode *
BST<Key, Value>::removeHelper(BSTNode *node, const Key &key, bool &removed) {

  if (node == nullptr)
    return nullptr;

  if (key < node->key) {
    node->left = removeHelper(node->left, key, removed);
  } else if (key > node->key) {
    node->right = removeHelper(node->right, key, removed);
  } else {
    removed = true;
    // Trường hợp 0 hoặc 1 con: thay thế trực tiếp bằng nhánh con còn lại
    if (node->left == nullptr) {
      BSTNode *temp = node->right;
      delete node;
      --size;
      return temp;
    } else if (node->right == nullptr) {
      BSTNode *temp = node->left;
      delete node;
      --size;
      return temp;
    }
    // Trường hợp đủ 2 con: chép dữ liệu từ in-order successor (nhỏ nhất nhánh phải) rồi xóa nó
    BSTNode *temp = findMin(node->right);
    node->key = temp->key;
    node->value = temp->value;
    node->right = removeHelper(node->right, temp->key, removed);
  }
  return node;
}

// Duyệt trung thứ tự LNR thu về danh sách giá trị theo khóa tăng dần - O(N)
template <typename Key, typename Value>
void BST<Key, Value>::inOrderHelper(BSTNode *node,
                                    Vector<Value> &result) const {

  if (node == nullptr)
    return;
  inOrderHelper(node->left, result);
  result.push_back(node->value);
  inOrderHelper(node->right, result);
}

// Duyệt truy vấn khoảng [minKey, maxKey], chỉ đi vào nhánh trái/phải khi còn khả năng giao khoảng - O(h + K)
template <typename Key, typename Value>
void BST<Key, Value>::rangeHelper(BSTNode *node, const Key &minKey,
                                  const Key &maxKey,
                                  Vector<Value> &result) const {

  if (node == nullptr)
    return;
  if (minKey < node->key) {
    rangeHelper(node->left, minKey, maxKey, result);
  }
  if (minKey <= node->key && node->key <= maxKey) {
    result.push_back(node->value);
  }
  if (maxKey > node->key) {
    rangeHelper(node->right, minKey, maxKey, result);
  }
}

// Duyệt hậu thứ tự LRN để xóa con trước cha - O(N)
template <typename Key, typename Value>
void BST<Key, Value>::clearHelper(BSTNode *node) {

  if (node == nullptr)
    return;
  clearHelper(node->left);
  clearHelper(node->right);
  delete node;
}

template <typename Key, typename Value>
BST<Key, Value>::BST() : root(nullptr), size(0) {}

template <typename Key, typename Value> BST<Key, Value>::~BST() { clear(); }

// Chèn hoặc cập nhật cặp (key, value) - O(h)
template <typename Key, typename Value>
void BST<Key, Value>::insert(const Key &key, const Value &value) {
  root = insertHelper(root, key, value);
}

// Tìm kiếm lặp (không tốn ngăn xếp đệ quy) trả về con trỏ tới Value hoặc nullptr - O(h) thời gian, O(1) bộ nhớ phụ
template <typename Key, typename Value>
Value *BST<Key, Value>::search(const Key &key) {
  BSTNode *curr = root;
  while (curr != nullptr) {
    if (key == curr->key) {
      return &(curr->value);
    } else if (key < curr->key) {
      curr = curr->left;
    } else {
      curr = curr->right;
    }
  }
  return nullptr;
}

// Tìm kiếm lặp phiên bản chỉ đọc - O(h) thời gian, O(1) bộ nhớ phụ
template <typename Key, typename Value>
const Value *BST<Key, Value>::search(const Key &key) const {
  BSTNode *curr = root;
  while (curr != nullptr) {
    if (key == curr->key) {
      return &(curr->value);
    } else if (key < curr->key) {
      curr = curr->left;
    } else {
      curr = curr->right;
    }
  }
  return nullptr;
}

// Xóa nút có khóa key - O(h)
template <typename Key, typename Value>
bool BST<Key, Value>::remove(const Key &key) {
  bool removed = false;
  root = removeHelper(root, key, removed);
  return removed;
}

// Xuất toàn bộ phần tử theo thứ tự khóa tăng dần - O(N)
template <typename Key, typename Value>
Vector<Value> BST<Key, Value>::toSortedVector() const {
  Vector<Value> result;
  inOrderHelper(root, result);
  return result;
}

// Tìm các phần tử có khóa nằm trong đoạn [minKey, maxKey] - O(h + K)
template <typename Key, typename Value>
Vector<Value> BST<Key, Value>::findRange(const Key &minKey,
                                         const Key &maxKey) const {
  Vector<Value> result;
  rangeHelper(root, minKey, maxKey, result);
  return result;
}

// Giải phóng toàn bộ cây về trạng thái rỗng - O(N)
template <typename Key, typename Value> void BST<Key, Value>::clear() {

  clearHelper(root);
  root = nullptr;
  size = 0;
}

template <typename Key, typename Value> int BST<Key, Value>::getSize() const {

  return size;
}

template <typename Key, typename Value> bool BST<Key, Value>::isEmpty() const {

  return size == 0;
}

#endif // BST_H
