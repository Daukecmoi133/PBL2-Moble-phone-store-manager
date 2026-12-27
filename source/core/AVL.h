/**
 * @file AVL.h
 * @brief Cây nhị phân tìm kiếm tự cân bằng AVL (`AVL<Key, Value>`) tự cài đặt (thay thế `std::map`).
 *
 * Vai trò trong kiến trúc dự án:
 * - Nâng cấp trực tiếp từ `BST.h` để khắc phục suy biến O(N), duy trì hệ số cân bằng
 *   `|height(left) - height(right)| <= 1` tại mọi nút qua 4 phép xoay chuẩn (LL, LR, RR, RL).
 * - Đảm bảo thời gian O(log N) trong trường hợp xấu nhất cho chèn, xóa, tìm kiếm, duyệt tăng dần
 *   và truy vấn khoảng `findRange` (dùng cho thống kê/lọc theo giá, ngày, khóa có thứ tự).
 * - Chỉ yêu cầu kiểu `Key` định nghĩa `operator<` (quan hệ thứ tự yếu nghiêm ngặt) và cài đặt
 *   đầy đủ Rule of Five (sao chép sâu + di chuyển O(1)).
 */

#ifndef AVL_H
#define AVL_H

#include "Vector.h"
#include <iostream>
#include <utility>

/**
 * @brief Cây nhị phân tìm kiếm tự cân bằng AVL ánh xạ `(Key, Value)` duy nhất theo khóa.
 * @tparam Key   Kiểu khóa hỗ trợ `operator<`.
 * @tparam Value Kiểu giá trị gắn với khóa.
 *
 * Độ phức tạp:
 * - `insert`, `getOrInsert`, `operator[]`, `search`, `contains`, `remove`: O(log N) xấu nhất.
 * - `findRange(minKey, maxKey)`: O(log N + K) với K là số nút nằm trong khoảng.
 * - `toSortedVector`, `forEachInOrder`, `clear`, Copy Constructor/Assignment: O(N).
 * - `getSize`, `isEmpty`, `getHeight`, Move Constructor/Assignment: O(1).
 * - Bộ nhớ: O(N).
 */
template <typename Key, typename Value> class AVL {
private:
  // Cấu trúc một nút trên cây AVL, lưu thêm chiều cao (height) để tính hệ số cân bằng trong O(1)
  struct AVLNode {
    Key key;
    Value value;
    AVLNode *left;
    AVLNode *right;
    int height;

    AVLNode(const Key &k, const Value &v);
  };

  AVLNode *root; // Con trỏ tới gốc cây AVL
  int nodeCount; // Tổng số nút hiện có trên cây

  int getNodeHeight(const AVLNode *node) const;    // Trả về chiều cao nút (nullptr -> 0) - O(1)
  int getBalanceFactor(const AVLNode *node) const; // Tính BF = height(left) - height(right) - O(1)
  void updateHeight(AVLNode *node);                // Cập nhật lại height từ 2 nút con - O(1)
  AVLNode *rotateRight(AVLNode *y);                // Phép xoay phải đơn (xử lý lệch trái LL) - O(1)
  AVLNode *rotateLeft(AVLNode *x);                 // Phép xoay trái đơn (xử lý lệch phải RR) - O(1)
  AVLNode *rebalance(AVLNode *node);               // Cân bằng lại nút với 4 trường hợp LL/LR/RR/RL - O(1)

  // Đệ quy chèn hoặc cập nhật giá trị theo khóa và tự cân bằng ngược lên gốc - O(log N)
  AVLNode *insertHelper(
      AVLNode *node, const Key &key,
      const Value &value);
  // Đệ quy tìm khóa; nếu chưa tồn tại thì chèn defaultValue và trả con trỏ qua outPtr - O(log N)
  AVLNode *getOrInsertHelper(AVLNode *node, const Key &key,
                             const Value &defaultValue, Value *&outPtr);
  // Tìm nút có khóa nhỏ nhất trong cây con (đi hết nhánh trái) - O(log N)
  AVLNode *findMin(AVLNode *node) const;
  // Đệ quy xóa nút theo khóa và tự cân bằng ngược lên gốc - O(log N)
  AVLNode *
  removeHelper(AVLNode *node, const Key &key,
               bool &removed);
  // Duyệt trung thứ tự LNR gom giá trị theo thứ tự khóa tăng dần - O(N)
  void inOrderHelper(AVLNode *node, Vector<Value> &result)
      const;
  // Duyệt trung thứ tự LNR áp dụng callback chỉ đọc fn(key, value) - O(N)
  template <typename Func>
  void forEachInOrderHelper(const AVLNode *node, Func &fn) const;
  // Duyệt trung thứ tự LNR áp dụng callback cho phép sửa value - O(N)
  template <typename Func>
  void forEachInOrderMutableHelper(AVLNode *node, Func &fn);
  // Duyệt trung thứ tự có cắt tỉa nhánh nằm ngoài khoảng [minKey, maxKey] - O(log N + K)
  void rangeHelper(AVLNode *node, const Key &minKey, const Key &maxKey,
                   Vector<Value> &result)
      const;
  // Duyệt hậu thứ tự LRN giải phóng toàn bộ cây con - O(N)
  void clearHelper(AVLNode *node);
  // Sao chép sâu toàn bộ cây con giữ nguyên cấu trúc và chiều cao - O(N)
  AVLNode *cloneHelper(const AVLNode *node) const;

public:
  AVL();                    // Hàm dựng mặc định tạo cây rỗng - O(1)
  AVL(const AVL &other);    // Copy Constructor sao chép sâu (Rule of Five) - O(N)
  AVL(AVL &&other) noexcept;// Move Constructor chuyển quyền sở hữu (Rule of Five) - O(1)
  ~AVL();                   // Destructor giải phóng toàn bộ nút (Rule of Five) - O(N)

  AVL &operator=(const AVL &other);     // Toán tử gán sao chép sâu theo copy-and-swap (Rule of Five) - O(N)
  AVL &operator=(AVL &&other) noexcept; // Toán tử gán di chuyển (Rule of Five) - O(N cũ) + O(1)

  void insert(const Key &key,
              const Value &value); // Chèn mới hoặc cập nhật value nếu khóa đã tồn tại - O(log N)
  Value &getOrInsert(const Key &key, const Value &defaultValue = Value()); // Lấy tham chiếu hoặc chèn mặc định - O(log N)
  Value &operator[](const Key &key);                                       // Truy xuất/chèn kiểu map[key] - O(log N)
  Value *search(const Key &key);   // Tìm kiếm lặp theo khóa (cho phép sửa Value) - O(log N), O(1) bộ nhớ phụ
  const Value *
  search(const Key &key) const; // Tìm kiếm lặp theo khóa (chỉ đọc) - O(log N), O(1) bộ nhớ phụ
  bool contains(const Key &key) const; // Kiểm tra khóa có tồn tại trên cây không - O(log N)
  bool remove(const Key &key);  // Xóa nút theo khóa (trả về true nếu xóa thành công) - O(log N)
  Vector<Value> toSortedVector()
      const; // Trả về Vector các Value theo thứ tự khóa tăng dần - O(N)
  Vector<Value> findRange(const Key &minKey, const Key &maxKey)
      const;    // Truy vấn các Value có khóa thuộc đoạn [minKey, maxKey] - O(log N + K)

  template <typename Func>
  void forEachInOrder(Func fn) const; // Duyệt trung thứ tự LNR (key, value) chỉ đọc - O(N)
  template <typename Func>
  void forEachInOrderMutable(Func fn); // Duyệt trung thứ tự LNR (key, value) cho phép sửa value - O(N)

  void clear(); // Xóa toàn bộ cây về trạng thái rỗng - O(N)

  int getSize() const;   // Trả về số lượng nút trên cây - O(1)
  size_t size() const;   // Trả về số lượng nút (tương thích size_t) - O(1)
  bool isEmpty() const;  // Kiểm tra cây rỗng - O(1)
  bool empty() const;    // Kiểm tra cây rỗng (tương thích STL) - O(1)
  int getHeight() const; // Trả về chiều cao hiện tại của cây AVL - O(1)
};

// ================= CÀI ĐẶT PHƯƠNG THỨC =================

// Khởi tạo nút lá mới với chiều cao mặc định bằng 1 - O(1)
template <typename Key, typename Value>
AVL<Key, Value>::AVLNode::AVLNode(const Key &k, const Value &v)
    : key(k), value(v), left(nullptr), right(nullptr), height(1) {}

// Lấy chiều cao của nút (quy ước nút rỗng có chiều cao 0) - O(1)
template <typename Key, typename Value>
int AVL<Key, Value>::getNodeHeight(const AVLNode *node) const {
  return node ? node->height : 0;
}

// Hệ số cân bằng BF = height(left) - height(right); cây cân bằng khi BF thuộc {-1, 0, 1} - O(1)
template <typename Key, typename Value>
int AVL<Key, Value>::getBalanceFactor(const AVLNode *node) const {
  return node ? (getNodeHeight(node->left) - getNodeHeight(node->right)) : 0;
}

// Tính lại chiều cao nút sau khi thay đổi liên kết cây con - O(1)
template <typename Key, typename Value>
void AVL<Key, Value>::updateHeight(AVLNode *node) {
  if (node == nullptr) {
    return;
  }
  int lh = getNodeHeight(node->left);
  int rh = getNodeHeight(node->right);
  node->height = 1 + (lh > rh ? lh : rh);
}

// Phép xoay phải đơn quanh nút y (đưa con trái x lên làm gốc mới, T2 chuyển thành con trái của y) - O(1)
template <typename Key, typename Value>
typename AVL<Key, Value>::AVLNode *AVL<Key, Value>::rotateRight(AVLNode *y) {
  AVLNode *x = y->left;
  AVLNode *T2 = x->right;

  x->right = y;
  y->left = T2;

  // Bắt buộc cập nhật chiều cao nút con (y) trước rồi mới tới gốc mới (x)
  updateHeight(y);
  updateHeight(x);

  return x;
}

// Phép xoay trái đơn quanh nút x (đưa con phải y lên làm gốc mới, T2 chuyển thành con phải của x) - O(1)
template <typename Key, typename Value>
typename AVL<Key, Value>::AVLNode *AVL<Key, Value>::rotateLeft(AVLNode *x) {
  AVLNode *y = x->right;
  AVLNode *T2 = y->left;

  y->left = x;
  x->right = T2;

  // Bắt buộc cập nhật chiều cao nút con (x) trước rồi mới tới gốc mới (y)
  updateHeight(x);
  updateHeight(y);

  return y;
}

// Khôi phục bất biến cân bằng AVL tại nút bằng 4 trường hợp xoay chuẩn (LL, LR, RR, RL) - O(1)
template <typename Key, typename Value>
typename AVL<Key, Value>::AVLNode *AVL<Key, Value>::rebalance(AVLNode *node) {
  if (node == nullptr) {
    return nullptr;
  }

  updateHeight(node);
  int balance = getBalanceFactor(node);

  // Nhánh trái cao hơn nhánh phải >= 2 bậc
  if (balance > 1) {
    if (getBalanceFactor(node->left) < 0) {
      // Trường hợp LR (Left-Right): xoay trái con trái trước để quy về LL
      node->left = rotateLeft(node->left);
    }
    // Trường hợp LL (Left-Left): xoay phải đơn tại node
    return rotateRight(node);
  }

  // Nhánh phải cao hơn nhánh trái >= 2 bậc
  if (balance < -1) {
    if (getBalanceFactor(node->right) > 0) {
      // Trường hợp RL (Right-Left): xoay phải con phải trước để quy về RR
      node->right = rotateRight(node->right);
    }
    // Trường hợp RR (Right-Right): xoay trái đơn tại node
    return rotateLeft(node);
  }

  return node;
}

// Đệ quy chèn khóa mới (hoặc cập nhật value nếu trùng khóa) và cân bằng ngược lên gốc - O(log N)
template <typename Key, typename Value>
typename AVL<Key, Value>::AVLNode *
AVL<Key, Value>::insertHelper(AVLNode *node, const Key &key,
                              const Value &value) {
  if (node == nullptr) {
    ++nodeCount;
    return new AVLNode(key, value);
  }
  if (key < node->key) {
    node->left = insertHelper(node->left, key, value);
  } else if (node->key < key) {
    node->right = insertHelper(node->right, key, value);
  } else {
    // Khóa đã tồn tại: cập nhật giá trị tại chỗ, cấu trúc cây không đổi nên không cần rebalance
    node->value = value;
    return node;
  }
  return rebalance(node);
}

// Đệ quy tìm nút theo khóa; nếu chưa có thì chèn mới defaultValue và lưu địa chỉ value vào outPtr - O(log N)
template <typename Key, typename Value>
typename AVL<Key, Value>::AVLNode *
AVL<Key, Value>::getOrInsertHelper(AVLNode *node, const Key &key,
                                   const Value &defaultValue, Value *&outPtr) {
  if (node == nullptr) {
    ++nodeCount;
    AVLNode *created = new AVLNode(key, defaultValue);
    outPtr = &(created->value);
    return created;
  }
  if (key < node->key) {
    node->left = getOrInsertHelper(node->left, key, defaultValue, outPtr);
  } else if (node->key < key) {
    node->right = getOrInsertHelper(node->right, key, defaultValue, outPtr);
  } else {
    outPtr = &(node->value);
    return node;
  }
  return rebalance(node);
}

// Tìm nút nhỏ nhất trong cây con (in-order successor khi xóa nút có 2 con) - O(log N)
template <typename Key, typename Value>
typename AVL<Key, Value>::AVLNode *
AVL<Key, Value>::findMin(AVLNode *node) const {
  while (node && node->left != nullptr) {
    node = node->left;
  }
  return node;
}

// Đệ quy xóa nút theo khóa và cân bằng lại mọi tổ tiên trên đường về gốc - O(log N)
template <typename Key, typename Value>
typename AVL<Key, Value>::AVLNode *
AVL<Key, Value>::removeHelper(AVLNode *node, const Key &key, bool &removed) {
  if (node == nullptr)
    return nullptr;

  if (key < node->key) {
    node->left = removeHelper(node->left, key, removed);
  } else if (node->key < key) {
    node->right = removeHelper(node->right, key, removed);
  } else {
    removed = true;
    // Trường hợp 0 hoặc 1 con: thay trực tiếp bằng con còn lại (hoặc nullptr)
    if (node->left == nullptr || node->right == nullptr) {
      AVLNode *temp = (node->left != nullptr) ? node->left : node->right;
      delete node;
      --nodeCount;
      return temp;
    }
    // Trường hợp đủ 2 con: chép dữ liệu nút nhỏ nhất bên phải rồi đệ quy xóa nút đó
    AVLNode *temp = findMin(node->right);
    node->key = temp->key;
    node->value = temp->value;
    bool dummyRemoved = false;
    node->right = removeHelper(node->right, temp->key, dummyRemoved);
  }
  return rebalance(node);
}

// Duyệt trung thứ tự LNR thu về danh sách giá trị tăng dần theo khóa - O(N)
template <typename Key, typename Value>
void AVL<Key, Value>::inOrderHelper(AVLNode *node,
                                    Vector<Value> &result) const {
  if (node == nullptr)
    return;
  inOrderHelper(node->left, result);
  result.push_back(node->value);
  inOrderHelper(node->right, result);
}

// Duyệt trung thứ tự LNR truyền (key, value) chỉ đọc cho hàm gọi lại - O(N)
template <typename Key, typename Value>
template <typename Func>
void AVL<Key, Value>::forEachInOrderHelper(const AVLNode *node,
                                           Func &fn) const {
  if (node == nullptr) return;
  forEachInOrderHelper(node->left, fn);
  fn(node->key, node->value);
  forEachInOrderHelper(node->right, fn);
}

// Duyệt trung thứ tự LNR cho phép cập nhật value tại chỗ (không đổi khóa) - O(N)
template <typename Key, typename Value>
template <typename Func>
void AVL<Key, Value>::forEachInOrderMutableHelper(AVLNode *node, Func &fn) {
  if (node == nullptr) return;
  forEachInOrderMutableHelper(node->left, fn);
  fn(node->key, node->value);
  forEachInOrderMutableHelper(node->right, fn);
}

// Truy vấn đoạn [minKey, maxKey] bằng cắt tỉa nhánh; chỉ dùng operator< để giữ tính tổng quát - O(log N + K)
template <typename Key, typename Value>
void AVL<Key, Value>::rangeHelper(AVLNode *node, const Key &minKey,
                                  const Key &maxKey,
                                  Vector<Value> &result) const {
  if (node == nullptr)
    return;
  if (minKey < node->key) {
    rangeHelper(node->left, minKey, maxKey, result);
  }
  // Tương đương minKey <= node->key && node->key <= maxKey chỉ bằng toán tử <
  if (!(node->key < minKey) && !(maxKey < node->key)) {
    result.push_back(node->value);
  }
  if (node->key < maxKey) {
    rangeHelper(node->right, minKey, maxKey, result);
  }
}

// Duyệt hậu thứ tự LRN để giải phóng con trước khi xóa nút cha - O(N)
template <typename Key, typename Value>
void AVL<Key, Value>::clearHelper(AVLNode *node) {
  if (node == nullptr)
    return;
  clearHelper(node->left);
  clearHelper(node->right);
  delete node;
}

// Nhân bản sâu cây con theo tiền thứ tự NLR (giữ nguyên cấu trúc cân bằng và height) - O(N)
template <typename Key, typename Value>
typename AVL<Key, Value>::AVLNode *
AVL<Key, Value>::cloneHelper(const AVLNode *node) const {
  if (node == nullptr) return nullptr;
  AVLNode *copy = new AVLNode(node->key, node->value);
  copy->height = node->height;
  copy->left = cloneHelper(node->left);
  copy->right = cloneHelper(node->right);
  return copy;
}

template <typename Key, typename Value>
AVL<Key, Value>::AVL() : root(nullptr), nodeCount(0) {}

// Copy Constructor (Rule of Five): sao chép sâu toàn bộ cây - O(N)
template <typename Key, typename Value>
AVL<Key, Value>::AVL(const AVL &other)
    : root(cloneHelper(other.root)), nodeCount(other.nodeCount) {}

// Move Constructor (Rule of Five): tiếp nhận con trỏ gốc từ other trong O(1)
template <typename Key, typename Value>
AVL<Key, Value>::AVL(AVL &&other) noexcept
    : root(other.root), nodeCount(other.nodeCount) {
  other.root = nullptr;
  other.nodeCount = 0;
}

// Destructor (Rule of Five): giải phóng toàn bộ các nút trên cây - O(N)
template <typename Key, typename Value> AVL<Key, Value>::~AVL() { clear(); }

// Toán tử gán sao chép (Rule of Five): dùng kỹ thuật copy-and-move đảm bảo an toàn ngoại lệ mạnh - O(N)
template <typename Key, typename Value>
AVL<Key, Value> &AVL<Key, Value>::operator=(const AVL &other) {
  if (this != &other) {
    AVL tmp(other);
    *this = std::move(tmp);
  }
  return *this;
}

// Toán tử gán di chuyển (Rule of Five): giải phóng cây cũ rồi tiếp nhận gốc cây từ other - O(N cũ)
template <typename Key, typename Value>
AVL<Key, Value> &AVL<Key, Value>::operator=(AVL &&other) noexcept {
  if (this != &other) {
    clear();
    root = other.root;
    nodeCount = other.nodeCount;
    other.root = nullptr;
    other.nodeCount = 0;
  }
  return *this;
}

// Chèn hoặc cập nhật cặp (key, value) - O(log N)
template <typename Key, typename Value>
void AVL<Key, Value>::insert(const Key &key, const Value &value) {
  root = insertHelper(root, key, value);
}

// Lấy tham chiếu tới value theo khóa, tự động chèn defaultValue nếu chưa tồn tại - O(log N)
template <typename Key, typename Value>
Value &AVL<Key, Value>::getOrInsert(const Key &key, const Value &defaultValue) {
  Value *outPtr = nullptr;
  root = getOrInsertHelper(root, key, defaultValue, outPtr);
  return *outPtr;
}

// Toán tử truy xuất/chèn theo khóa (tương tự std::map::operator[]) - O(log N)
template <typename Key, typename Value>
Value &AVL<Key, Value>::operator[](const Key &key) {
  return getOrInsert(key, Value());
}

// Tìm kiếm lặp theo khóa (không tốn stack đệ quy), trả con trỏ Value hoặc nullptr - O(log N)
template <typename Key, typename Value>
Value *AVL<Key, Value>::search(const Key &key) {
  AVLNode *curr = root;
  while (curr != nullptr) {
    if (key < curr->key) {
      curr = curr->left;
    } else if (curr->key < key) {
      curr = curr->right;
    } else {
      return &(curr->value);
    }
  }
  return nullptr;
}

// Tìm kiếm lặp phiên bản chỉ đọc - O(log N)
template <typename Key, typename Value>
const Value *AVL<Key, Value>::search(const Key &key) const {
  AVLNode *curr = root;
  while (curr != nullptr) {
    if (key < curr->key) {
      curr = curr->left;
    } else if (curr->key < key) {
      curr = curr->right;
    } else {
      return &(curr->value);
    }
  }
  return nullptr;
}

// Kiểm tra khóa có tồn tại trên cây không - O(log N)
template <typename Key, typename Value>
bool AVL<Key, Value>::contains(const Key &key) const {
  return search(key) != nullptr;
}

// Xóa nút có khóa key khỏi cây AVL - O(log N)
template <typename Key, typename Value>
bool AVL<Key, Value>::remove(const Key &key) {
  bool removed = false;
  root = removeHelper(root, key, removed);
  return removed;
}

// Xuất toàn bộ giá trị theo thứ tự khóa tăng dần - O(N)
template <typename Key, typename Value>
Vector<Value> AVL<Key, Value>::toSortedVector() const {
  Vector<Value> result;
  inOrderHelper(root, result);
  return result;
}

// Truy vấn các phần tử có khóa nằm trong đoạn [minKey, maxKey] - O(log N + K)
template <typename Key, typename Value>
Vector<Value> AVL<Key, Value>::findRange(const Key &minKey,
                                         const Key &maxKey) const {
  Vector<Value> result;
  rangeHelper(root, minKey, maxKey, result);
  return result;
}

// Duyệt toàn bộ cây theo thứ tự khóa tăng dần (chỉ đọc) - O(N)
template <typename Key, typename Value>
template <typename Func>
void AVL<Key, Value>::forEachInOrder(Func fn) const {
  forEachInOrderHelper(root, fn);
}

// Duyệt toàn bộ cây theo thứ tự khóa tăng dần (cho phép sửa value) - O(N)
template <typename Key, typename Value>
template <typename Func>
void AVL<Key, Value>::forEachInOrderMutable(Func fn) {
  forEachInOrderMutableHelper(root, fn);
}

// Xóa sạch toàn bộ nút trên cây - O(N)
template <typename Key, typename Value> void AVL<Key, Value>::clear() {
  clearHelper(root);
  root = nullptr;
  nodeCount = 0;
}

template <typename Key, typename Value> int AVL<Key, Value>::getSize() const {
  return nodeCount;
}

template <typename Key, typename Value> size_t AVL<Key, Value>::size() const {
  return static_cast<size_t>(nodeCount);
}

template <typename Key, typename Value> bool AVL<Key, Value>::isEmpty() const {
  return nodeCount == 0;
}

template <typename Key, typename Value> bool AVL<Key, Value>::empty() const {
  return nodeCount == 0;
}

template <typename Key, typename Value> int AVL<Key, Value>::getHeight() const {
  return getNodeHeight(root);
}

#endif // AVL_H
