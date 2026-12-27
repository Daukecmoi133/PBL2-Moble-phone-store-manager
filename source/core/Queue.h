/**
 * @file Queue.h
 * @brief Cấu trúc dữ liệu hàng đợi FIFO (First-In, First-Out) tự cài đặt bằng template.
 *
 * Vai trò trong kiến trúc dự án:
 * - Cung cấp bộ điều hợp (Container Adapter) hoạt động theo nguyên tắc FIFO trên nền `LinkedList<T>`.
 * - Nhờ hai con trỏ `head` và `tail` của danh sách liên kết đôi, mọi thao tác thêm cuối (`push`),
 *   lấy đầu (`pop`) và xem hai đầu (`front`, `back`) đều đạt thời gian O(1) chặt.
 */

#ifndef QUEUE_H
#define QUEUE_H

#include "LinkedList.h"
#include <stdexcept>

/**
 * @brief Hàng đợi tổng quát theo cơ chế FIFO, lưu trữ trên nền `LinkedList<T>`.
 * @tparam T Kiểu dữ liệu của phần tử trong hàng đợi.
 */
template <typename T>
class Queue {
private:
    LinkedList<T> list; // Danh sách liên kết đôi nền lưu trữ phần tử (head = đầu, tail = cuối)

public:
    Queue();  // Khởi tạo hàng đợi rỗng - O(1)
    ~Queue(); // Giải phóng hàng đợi (ủy quyền cho hàm hủy LinkedList<T>) - O(N)

    void push(const T& val); // Thêm bản sao phần tử (lvalue) vào cuối hàng đợi - O(1)
    void push(T&& val);      // Thêm phần tử (rvalue) vào cuối hàng đợi - O(1)
    bool pop();              // Loại bỏ phần tử ở đầu hàng đợi (trả về false nếu rỗng) - O(1)

    T& front();              // Truy xuất tham chiếu phần tử đầu hàng đợi (cho phép sửa) - O(1)
    const T& front() const;  // Truy xuất tham chiếu hằng phần tử đầu hàng đợi (chỉ đọc) - O(1)

    T& back();               // Truy xuất tham chiếu phần tử cuối hàng đợi (cho phép sửa) - O(1)
    const T& back() const;   // Truy xuất tham chiếu hằng phần tử cuối hàng đợi (chỉ đọc) - O(1)

    int getSize() const;     // Trả về số phần tử hiện có trong hàng đợi - O(1)
    bool isEmpty() const;    // Kiểm tra hàng đợi có rỗng không - O(1)
    void clear();            // Giải phóng toàn bộ phần tử trong hàng đợi - O(N)
};

// ================= CÀI ĐẶT PHƯƠNG THỨC =================
// Mọi thao tác đều ủy quyền trực tiếp cho hai đầu head/tail của LinkedList<T>.

template <typename T>
Queue<T>::Queue() = default;

template <typename T>
Queue<T>::~Queue() = default;

// Thêm phần tử lvalue vào cuối hàng đợi - O(1)
template <typename T>
void Queue<T>::push(const T& val) {
    list.push_back(val);
}

// Thêm phần tử rvalue vào cuối hàng đợi - O(1)
template <typename T>
void Queue<T>::push(T&& val) {
    list.push_back(std::move(val));
}

// Xóa phần tử ở đầu hàng đợi - O(1)
template <typename T>
bool Queue<T>::pop() {
    return list.pop_front();
}

// Truy xuất phần tử đầu hàng đợi qua con trỏ head (ném std::runtime_error nếu rỗng) - O(1)
template <typename T>
T& Queue<T>::front() {
    if (list.isEmpty()) {
        throw std::runtime_error("Queue is empty");
    }
    return list.getHead()->data;
}

// Truy xuất phần tử đầu hàng đợi chỉ đọc qua con trỏ head - O(1)
template <typename T>
const T& Queue<T>::front() const {
    if (list.isEmpty()) {
        throw std::runtime_error("Queue is empty");
    }
    return list.getHead()->data;
}

// Truy xuất phần tử cuối hàng đợi qua con trỏ tail (ném std::runtime_error nếu rỗng) - O(1)
template <typename T>
T& Queue<T>::back() {
    if (list.isEmpty()) {
        throw std::runtime_error("Queue is empty");
    }
    return list.getTail()->data;
}

// Truy xuất phần tử cuối hàng đợi chỉ đọc qua con trỏ tail - O(1)
template <typename T>
const T& Queue<T>::back() const {
    if (list.isEmpty()) {
        throw std::runtime_error("Queue is empty");
    }
    return list.getTail()->data;
}

// Trả về số lượng phần tử hiện tại - O(1)
template <typename T>
int Queue<T>::getSize() const {
    return list.getSize();
}

// Kiểm tra hàng đợi có rỗng không - O(1)
template <typename T>
bool Queue<T>::isEmpty() const {
    return list.isEmpty();
}

// Giải phóng toàn bộ phần tử trong hàng đợi - O(N)
template <typename T>
void Queue<T>::clear() {
    list.clear();
}

#endif // QUEUE_H
