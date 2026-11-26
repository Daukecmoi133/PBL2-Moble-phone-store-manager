#ifndef AVL_H
#define AVL_H

#include "Vector.h"
#include <iostream>
#include <utility>

// Template : dùng để tái sử dụng cho nhiều kiểu dữ liệu khác nhau (chỉ yêu cầu Key có operator<)
template <typename Key, typename Value> class AVL {
private:
  struct AVLNode {
    Key key;
    Value value;
    AVLNode *left;
    AVLNode *right;
    int height;

    AVLNode(const Key &k, const Value &v);
  };

  AVLNode *root;
  int nodeCount;

  int getNodeHeight(const AVLNode *node) const;
  int getBalanceFactor(const AVLNode *node) const;
  void updateHeight(AVLNode *node);
  AVLNode *rotateRight(AVLNode *y);
  AVLNode *rotateLeft(AVLNode *x);
  AVLNode *rebalance(AVLNode *node);

  AVLNode *insertHelper(
      AVLNode *node, const Key &key,
      const Value &value); // Hàm có chức năng cập nhật cây khi có node mới
  AVLNode *getOrInsertHelper(AVLNode *node, const Key &key,
                             const Value &defaultValue, Value *&outPtr);
  AVLNode *findMin(AVLNode *node) const; // Hàm trả về min của cây
  AVLNode *
  removeHelper(AVLNode *node, const Key &key,
               bool &removed); // Hàm có chức năng cập nhật cây sau khi xóa
  void inOrderHelper(AVLNode *node, Vector<Value> &result)
      const; // Hàm có chức năng chuyển cây về 1 Vector không giảm dần Value
  template <typename Func>
  void forEachInOrderHelper(const AVLNode *node, Func &fn) const;
  template <typename Func>
  void forEachInOrderMutableHelper(AVLNode *node, Func &fn);
  void rangeHelper(AVLNode *node, const Key &minKey, const Key &maxKey,
                   Vector<Value> &result)
      const; // Hàm có chức năng lấy 1 Vector các Value trong khoảng cho trước
  void clearHelper(AVLNode *node); // Hàm có chức năng giải phóng cây
  AVLNode *cloneHelper(const AVLNode *node) const; // Sao chép sâu cây con

public:
  AVL();                    // Hàm dựng không tham số
  AVL(const AVL &other);    // Hàm sao chép sâu
  AVL(AVL &&other) noexcept;// Hàm di chuyển
  ~AVL();                   // Hàm hủy

  AVL &operator=(const AVL &other);     // Gán sao chép sâu
  AVL &operator=(AVL &&other) noexcept; // Gán di chuyển

  void insert(const Key &key,
              const Value &value); // Hàm insert đúng quy chuẩn tên gọi
  Value &getOrInsert(const Key &key, const Value &defaultValue = Value());
  Value &operator[](const Key &key);
  Value *search(const Key &key);   // Hàm search cho phép sửa dữ liệu
  const Value *
  search(const Key &key) const; // Hàm search không cho phép sửa dữ liệu
  bool contains(const Key &key) const; // Kiểm tra tồn tại khóa
  bool remove(const Key &key);  // Hàm remove đúng tiêu chuẩn tên gọi
  Vector<Value> toSortedVector()
      const; // Hàm lấy 1 Vector gồm các Value của cây theo thứ tự tăng dần
  Vector<Value> findRange(const Key &minKey, const Key &maxKey)
      const;    // Hàm lấy Vector Value theo khoảng đúng tiêu chuẩn tên gọi

  template <typename Func>
  void forEachInOrder(Func fn) const; // Duyệt trung thứ tự LNR (key, value) chỉ đọc
  template <typename Func>
  void forEachInOrderMutable(Func fn); // Duyệt trung thứ tự LNR (key, value) cho phép sửa value

  void clear(); // Hàm clear đúng tiêu chuẩn tên gọi

  int getSize() const;   // Hàm trả về kích thước cây
  size_t size() const;   // Tương thích size_t
  bool isEmpty() const;  // Hàm trả về liệu cây có rỗng không
  bool empty() const;
  int getHeight() const; // Hàm trả về chiều cao cây AVL
};

// ================= IMPLEMENTATION =================

template <typename Key, typename Value>
AVL<Key, Value>::AVLNode::AVLNode(const Key &k, const Value &v)
    : key(k), value(v), left(nullptr), right(nullptr), height(1) {}

template <typename Key, typename Value>
int AVL<Key, Value>::getNodeHeight(const AVLNode *node) const {
  return node ? node->height : 0;
}

template <typename Key, typename Value>
int AVL<Key, Value>::getBalanceFactor(const AVLNode *node) const {
  return node ? (getNodeHeight(node->left) - getNodeHeight(node->right)) : 0;
}

template <typename Key, typename Value>
void AVL<Key, Value>::updateHeight(AVLNode *node) {
  if (node == nullptr) {
    return;
  }
  int lh = getNodeHeight(node->left);
  int rh = getNodeHeight(node->right);
  node->height = 1 + (lh > rh ? lh : rh);
}

template <typename Key, typename Value>
typename AVL<Key, Value>::AVLNode *AVL<Key, Value>::rotateRight(AVLNode *y) {
  AVLNode *x = y->left;
  AVLNode *T2 = x->right;

  x->right = y;
  y->left = T2;

  updateHeight(y);
  updateHeight(x);

  return x;
}

template <typename Key, typename Value>
typename AVL<Key, Value>::AVLNode *AVL<Key, Value>::rotateLeft(AVLNode *x) {
  AVLNode *y = x->right;
  AVLNode *T2 = y->left;

  y->left = x;
  x->right = T2;

  updateHeight(x);
  updateHeight(y);

  return y;
}

template <typename Key, typename Value>
typename AVL<Key, Value>::AVLNode *AVL<Key, Value>::rebalance(AVLNode *node) {
  if (node == nullptr) {
    return nullptr;
  }

  updateHeight(node);
  int balance = getBalanceFactor(node);

  // Lệch trái (Left-Left / Left-Right)
  if (balance > 1) {
    if (getBalanceFactor(node->left) < 0) {
      node->left = rotateLeft(node->left);
    }
    return rotateRight(node);
  }

  // Lệch phải (Right-Right / Right-Left)
  if (balance < -1) {
    if (getBalanceFactor(node->right) > 0) {
      node->right = rotateRight(node->right);
    }
    return rotateLeft(node);
  }

  return node;
}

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
    node->value = value;
    return node;
  }
  return rebalance(node);
}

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

template <typename Key, typename Value>
typename AVL<Key, Value>::AVLNode *
AVL<Key, Value>::findMin(AVLNode *node) const {
  while (node && node->left != nullptr) {
    node = node->left;
  }
  return node;
}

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
    // Trường hợp 0 hoặc 1 con
    if (node->left == nullptr || node->right == nullptr) {
      AVLNode *temp = (node->left != nullptr) ? node->left : node->right;
      delete node;
      --nodeCount;
      return temp;
    }
    // Trường hợp 2 con: tìm node nhỏ nhất bên cây con phải
    AVLNode *temp = findMin(node->right);
    node->key = temp->key;
    node->value = temp->value;
    bool dummyRemoved = false;
    node->right = removeHelper(node->right, temp->key, dummyRemoved);
  }
  return rebalance(node);
}

template <typename Key, typename Value>
void AVL<Key, Value>::inOrderHelper(AVLNode *node,
                                    Vector<Value> &result) const {
  if (node == nullptr)
    return;
  inOrderHelper(node->left, result);
  result.push_back(node->value);
  inOrderHelper(node->right, result);
}

template <typename Key, typename Value>
template <typename Func>
void AVL<Key, Value>::forEachInOrderHelper(const AVLNode *node,
                                           Func &fn) const {
  if (node == nullptr) return;
  forEachInOrderHelper(node->left, fn);
  fn(node->key, node->value);
  forEachInOrderHelper(node->right, fn);
}

template <typename Key, typename Value>
template <typename Func>
void AVL<Key, Value>::forEachInOrderMutableHelper(AVLNode *node, Func &fn) {
  if (node == nullptr) return;
  forEachInOrderMutableHelper(node->left, fn);
  fn(node->key, node->value);
  forEachInOrderMutableHelper(node->right, fn);
}

template <typename Key, typename Value>
void AVL<Key, Value>::rangeHelper(AVLNode *node, const Key &minKey,
                                  const Key &maxKey,
                                  Vector<Value> &result) const {
  if (node == nullptr)
    return;
  if (minKey < node->key) {
    rangeHelper(node->left, minKey, maxKey, result);
  }
  if (!(node->key < minKey) && !(maxKey < node->key)) {
    result.push_back(node->value);
  }
  if (node->key < maxKey) {
    rangeHelper(node->right, minKey, maxKey, result);
  }
}

template <typename Key, typename Value>
void AVL<Key, Value>::clearHelper(AVLNode *node) {
  if (node == nullptr)
    return;
  clearHelper(node->left);
  clearHelper(node->right);
  delete node;
}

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

template <typename Key, typename Value>
AVL<Key, Value>::AVL(const AVL &other)
    : root(cloneHelper(other.root)), nodeCount(other.nodeCount) {}

template <typename Key, typename Value>
AVL<Key, Value>::AVL(AVL &&other) noexcept
    : root(other.root), nodeCount(other.nodeCount) {
  other.root = nullptr;
  other.nodeCount = 0;
}

template <typename Key, typename Value> AVL<Key, Value>::~AVL() { clear(); }

template <typename Key, typename Value>
AVL<Key, Value> &AVL<Key, Value>::operator=(const AVL &other) {
  if (this != &other) {
    AVL tmp(other);
    *this = std::move(tmp);
  }
  return *this;
}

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

template <typename Key, typename Value>
void AVL<Key, Value>::insert(const Key &key, const Value &value) {
  root = insertHelper(root, key, value);
}

template <typename Key, typename Value>
Value &AVL<Key, Value>::getOrInsert(const Key &key, const Value &defaultValue) {
  Value *outPtr = nullptr;
  root = getOrInsertHelper(root, key, defaultValue, outPtr);
  return *outPtr;
}

template <typename Key, typename Value>
Value &AVL<Key, Value>::operator[](const Key &key) {
  return getOrInsert(key, Value());
}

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

template <typename Key, typename Value>
bool AVL<Key, Value>::contains(const Key &key) const {
  return search(key) != nullptr;
}

template <typename Key, typename Value>
bool AVL<Key, Value>::remove(const Key &key) {
  bool removed = false;
  root = removeHelper(root, key, removed);
  return removed;
}

template <typename Key, typename Value>
Vector<Value> AVL<Key, Value>::toSortedVector() const {
  Vector<Value> result;
  inOrderHelper(root, result);
  return result;
}

template <typename Key, typename Value>
Vector<Value> AVL<Key, Value>::findRange(const Key &minKey,
                                         const Key &maxKey) const {
  Vector<Value> result;
  rangeHelper(root, minKey, maxKey, result);
  return result;
}

template <typename Key, typename Value>
template <typename Func>
void AVL<Key, Value>::forEachInOrder(Func fn) const {
  forEachInOrderHelper(root, fn);
}

template <typename Key, typename Value>
template <typename Func>
void AVL<Key, Value>::forEachInOrderMutable(Func fn) {
  forEachInOrderMutableHelper(root, fn);
}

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
