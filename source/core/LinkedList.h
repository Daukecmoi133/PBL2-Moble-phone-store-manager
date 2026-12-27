/**
 * @file LinkedList.h
 * @brief Cấu trúc dữ liệu danh sách liên kết đôi (Doubly Linked List) tự cài đặt bằng template.
 *
 * Vai trò trong kiến trúc dự án:
 * - Cung cấp cấu trúc lưu trữ động không cần vùng nhớ liên tiếp, hỗ trợ chèn/xóa hai đầu O(1).
 * - Đóng vai trò lớp nền cho cấu trúc hàng đợi `Queue<T>` và cài đặt đầy đủ Rule of Five
 *   nhằm tránh rò rỉ bộ nhớ và lỗi giải phóng kép (double-free).
 */

#ifndef LINKEDLIST_H
#define LINKEDLIST_H

#include <iostream>
#include <stdexcept>
#include <utility>

/**
 * @brief Node của danh sách liên kết đôi, lưu dữ liệu cùng hai con trỏ liên kết `prev` và `next`.
 * @tparam T Kiểu dữ liệu lưu trong mỗi Node.
 */
template <typename T>
struct ListNode {
    T data;         // Dữ liệu lưu trữ trong Node
    ListNode* prev; // Con trỏ trỏ tới Node đứng trước
    ListNode* next; // Con trỏ trỏ tới Node đứng sau

    ListNode(const T& val); // Tạo Node bằng sao chép dữ liệu (lvalue) - O(1)
    ListNode(T&& val);      // Tạo Node bằng di chuyển dữ liệu (rvalue) - O(1)
};

/**
 * @brief Danh sách liên kết đôi tổng quát quản lý bởi cặp con trỏ `head` và `tail`.
 * @tparam T Kiểu dữ liệu phần tử.
 *
 * Độ phức tạp chính:
 * - `push_front`, `push_back`, `pop_front`, `pop_back`, `getSize`, `isEmpty`: O(1).
 * - `get(index)`, `removeAt(index)`, `clear`, Copy Constructor/Assignment: O(N).
 * - Move Constructor/Assignment: O(1).
 */
template <typename T>
class LinkedList {
private:
    ListNode<T>* head; // Con trỏ tới Node đầu danh sách
    ListNode<T>* tail; // Con trỏ tới Node cuối danh sách
    int size;          // Số lượng Node hiện có

public:
    LinkedList();                                      // Hàm dựng khởi tạo danh sách rỗng - O(1)
    ~LinkedList();                                     // Destructor giải phóng toàn bộ Node (Rule of Five) - O(N)
    LinkedList(const LinkedList& other);               // Copy Constructor sao chép sâu (Rule of Five) - O(N)
    LinkedList(LinkedList&& other) noexcept;           // Move Constructor chuyển quyền sở hữu (Rule of Five) - O(1)

    LinkedList& operator=(const LinkedList& other);    // Toán tử gán sao chép sâu (Rule of Five) - O(N)
    LinkedList& operator=(LinkedList&& other) noexcept;// Toán tử gán di chuyển (Rule of Five) - O(1)

    void push_back(const T& val);                      // Thêm phần tử vào cuối danh sách - O(1)
    void push_front(const T& val);                     // Thêm phần tử vào đầu danh sách - O(1)
    bool pop_front();                                  // Xóa phần tử đầu danh sách - O(1)
    bool pop_back();                                   // Xóa phần tử cuối danh sách - O(1)

    T& get(int index);                                 // Truy xuất phần tử tại index (cho phép sửa) - O(N)
    const T& get(int index) const;                     // Truy xuất phần tử tại index (chỉ đọc) - O(N)

    bool removeAt(int index);                          // Xóa phần tử tại vị trí index - O(N)
    void clear();                                      // Giải phóng toàn bộ các Node - O(N)

    int getSize() const;                               // Trả về số lượng phần tử - O(1)
    bool isEmpty() const;                              // Kiểm tra danh sách rỗng - O(1)
    ListNode<T>* getHead() const;                      // Trả về con trỏ head - O(1)
    ListNode<T>* getTail() const;                      // Trả về con trỏ tail - O(1)
};

// ================= CÀI ĐẶT PHƯƠNG THỨC =================

// Hàm dựng Node cho lvalue (sao chép dữ liệu) - O(1)
template <typename T>
ListNode<T>::ListNode(const T& val) : data(val), prev(nullptr), next(nullptr) {}

// Hàm dựng Node cho rvalue (di chuyển dữ liệu bằng std::move) - O(1)
template <typename T>
ListNode<T>::ListNode(T&& val) : data(std::move(val)), prev(nullptr), next(nullptr) {}

// Khởi tạo danh sách rỗng - O(1)
template <typename T>
LinkedList<T>::LinkedList() : head(nullptr), tail(nullptr), size(0) {}

// Destructor (Rule of Five): giải phóng toàn bộ chuỗi Node - O(N)
template <typename T>
LinkedList<T>::~LinkedList() {
    clear();
}

// Copy Constructor (Rule of Five): sao chép sâu toàn bộ các Node theo đúng thứ tự - O(N)
template <typename T>
LinkedList<T>::LinkedList(const LinkedList& other) : head(nullptr), tail(nullptr), size(0) {
    ListNode<T>* curr = other.head;
    while (curr != nullptr) {
        push_back(curr->data);
        curr = curr->next;
    }
}

// Move Constructor (Rule of Five): tiếp nhận con trỏ head/tail từ other và đặt other về rỗng - O(1)
template <typename T>
LinkedList<T>::LinkedList(LinkedList&& other) noexcept 
    : head(other.head), tail(other.tail), size(other.size) {
    other.head = nullptr;
    other.tail = nullptr;
    other.size = 0;
}

// Toán tử gán sao chép sâu (Rule of Five): xóa dữ liệu cũ rồi chép lại toàn bộ từ other - O(N + M)
template <typename T>
LinkedList<T>& LinkedList<T>::operator=(const LinkedList& other) {
    if (this != &other) {
        clear();
        ListNode<T>* curr = other.head;
        while (curr != nullptr) {
            push_back(curr->data);
            curr = curr->next;
        }
    }
    return *this;
}

// Toán tử gán di chuyển (Rule of Five): giải phóng danh sách cũ rồi tiếp nhận quyền sở hữu từ other - O(N)
template <typename T>
LinkedList<T>& LinkedList<T>::operator=(LinkedList&& other) noexcept {
    if (this != &other) {
        clear();
        head = other.head;
        tail = other.tail;
        size = other.size;

        other.head = nullptr;
        other.tail = nullptr;
        other.size = 0;
    }
    return *this;
}

// Chèn Node mới vào cuối danh sách và cập nhật con trỏ tail - O(1)
template <typename T>
void LinkedList<T>::push_back(const T& val) {
    ListNode<T>* newNode = new ListNode<T>(val);
    if (tail == nullptr) {
        head = tail = newNode;
    } else {
        tail->next = newNode;
        newNode->prev = tail;
        tail = newNode;
    }
    ++size;
}

// Chèn Node mới vào đầu danh sách và cập nhật con trỏ head - O(1)
template <typename T>
void LinkedList<T>::push_front(const T& val) {
    ListNode<T>* newNode = new ListNode<T>(val);
    if (head == nullptr) {
        head = tail = newNode;
    } else {
        newNode->next = head;
        head->prev = newNode;
        head = newNode;
    }
    ++size;
}

// Xóa Node đầu danh sách và cập nhật liên kết đôi (trả về false nếu rỗng) - O(1)
template <typename T>
bool LinkedList<T>::pop_front() {
    if (head == nullptr) return false;
    ListNode<T>* temp = head;
    head = head->next;
    if (head != nullptr) {
        head->prev = nullptr;
    } else {
        tail = nullptr;
    }
    delete temp;
    --size;
    return true;
}

// Xóa Node cuối danh sách và cập nhật liên kết đôi (trả về false nếu rỗng) - O(1)
template <typename T>
bool LinkedList<T>::pop_back() {
    if (tail == nullptr) return false;
    ListNode<T>* temp = tail;
    tail = tail->prev;
    if (tail != nullptr) {
        tail->next = nullptr;
    } else {
        head = nullptr;
    }
    delete temp;
    --size;
    return true;
}

// Duyệt tuyến tính từ head đến vị trí index để lấy tham chiếu (ném out_of_range nếu sai chỉ số) - O(N)
template <typename T>
T& LinkedList<T>::get(int index) {
    if (index < 0 || index >= size) {
        throw std::out_of_range("Index out of range in LinkedList");
    }
    ListNode<T>* curr = head;
    for (int i = 0; i < index; ++i) {
        curr = curr->next;
    }
    return curr->data;
}

// Duyệt tuyến tính chỉ đọc từ head đến vị trí index - O(N)
template <typename T>
const T& LinkedList<T>::get(int index) const {
    if (index < 0 || index >= size) {
        throw std::out_of_range("Index out of range in LinkedList");
    }
    ListNode<T>* curr = head;
    for (int i = 0; i < index; ++i) {
        curr = curr->next;
    }
    return curr->data;
}

// Xóa Node tại vị trí index và nối lại cặp con trỏ prev/next xung quanh - O(N) (O(1) tại hai đầu)
template <typename T>
bool LinkedList<T>::removeAt(int index) {
    if (index < 0 || index >= size) return false;
    if (index == 0) return pop_front();
    if (index == size - 1) return pop_back();

    ListNode<T>* curr = head;
    for (int i = 0; i < index; ++i) {
        curr = curr->next;
    }
    curr->prev->next = curr->next;
    curr->next->prev = curr->prev;
    delete curr;
    --size;
    return true;
}

// Duyệt và giải phóng bộ nhớ từng Node trong danh sách - O(N)
template <typename T>
void LinkedList<T>::clear() {
    ListNode<T>* curr = head;
    while (curr != nullptr) {
        ListNode<T>* next = curr->next;
        delete curr;
        curr = next;
    }
    head = tail = nullptr;
    size = 0;
}

template <typename T>
int LinkedList<T>::getSize() const {
    return size;
}

template <typename T>
bool LinkedList<T>::isEmpty() const {
    return size == 0;
}

template <typename T>
ListNode<T>* LinkedList<T>::getHead() const {
    return head;
}

template <typename T>
ListNode<T>* LinkedList<T>::getTail() const {
    return tail;
}

#endif // LINKEDLIST_H
