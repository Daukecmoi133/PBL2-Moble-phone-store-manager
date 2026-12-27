/**
 * @file Stack.h
 * @brief Cấu trúc dữ liệu ngăn xếp LIFO (Last-In, First-Out) tự cài đặt bằng template.
 *
 * Vai trò trong kiến trúc dự án:
 * - Cung cấp bộ điều hợp (Container Adapter) hoạt động theo nguyên tắc LIFO dựa trên `Vector<T>`.
 * - Tận dụng tính cục bộ bộ nhớ đệm (cache locality) của mảng động, đạt O(1) khấu hao cho `push`
 *   và O(1) cho `pop`, `top`, tự động kế thừa quản lý bộ nhớ (Rule of Five) từ `Vector<T>`.
 */

#ifndef STACK_H
#define STACK_H

#include "Vector.h"
#include <stdexcept>

/**
 * @brief Ngăn xếp tổng quát hoạt động theo cơ chế LIFO, lưu trữ trên nền `Vector<T>`.
 * @tparam T Kiểu dữ liệu của phần tử trong ngăn xếp.
 */
template <typename T>
class Stack {
private:
    Vector<T> vec; // Mảng động nền lưu trữ các phần tử (đỉnh ngăn xếp là phần tử cuối cùng)

public:
    Stack();  // Khởi tạo ngăn xếp rỗng - O(1)
    ~Stack(); // Giải phóng ngăn xếp (ủy quyền cho hàm hủy Vector<T>) - O(1)

    void push(const T& val); // Đẩy bản sao phần tử (lvalue) lên đỉnh - O(1) khấu hao, O(N) khi mở rộng
    void push(T&& val);      // Di chuyển phần tử (rvalue) lên đỉnh - O(1) khấu hao, O(N) khi mở rộng
    bool pop();              // Xóa phần tử ở đỉnh ngăn xếp (trả về false nếu rỗng) - O(1)

    T& top();                // Truy xuất tham chiếu phần tử đỉnh (cho phép sửa) - O(1)
    const T& top() const;    // Truy xuất tham chiếu hằng phần tử đỉnh (chỉ đọc) - O(1)

    int getSize() const;     // Trả về số lượng phần tử hiện có - O(1)
    bool isEmpty() const;    // Kiểm tra ngăn xếp rỗng - O(1)
    void clear();            // Xóa toàn bộ phần tử trong ngăn xếp - O(N)
};

// ================= CÀI ĐẶT PHƯƠNG THỨC =================
// Mọi thao tác được ủy quyền trực tiếp cho vùng nhớ cuối của Vector<T>.

template <typename T>
Stack<T>::Stack() = default;

template <typename T>
Stack<T>::~Stack() = default;

// Đẩy bản sao lvalue vào đỉnh ngăn xếp - O(1) khấu hao
template <typename T>
void Stack<T>::push(const T& val) {
    vec.push_back(val);
}

// Đẩy rvalue vào đỉnh ngăn xếp bằng move semantics - O(1) khấu hao
template <typename T>
void Stack<T>::push(T&& val) {
    vec.push_back(std::move(val));
}

// Loại bỏ phần tử đỉnh ngăn xếp - O(1)
template <typename T>
bool Stack<T>::pop() {
    if (vec.isEmpty()) return false;
    vec.pop_back();
    return true;
}

// Lấy tham chiếu phần tử đỉnh (ném std::runtime_error nếu rỗng) - O(1)
template <typename T>
T& Stack<T>::top() {
    if (vec.isEmpty()) {
        throw std::runtime_error("Stack is empty");
    }
    return vec[vec.getSize() - 1];
}

// Lấy tham chiếu chỉ đọc phần tử đỉnh (ném std::runtime_error nếu rỗng) - O(1)
template <typename T>
const T& Stack<T>::top() const {
    if (vec.isEmpty()) {
        throw std::runtime_error("Stack is empty");
    }
    return vec[vec.getSize() - 1];
}

// Trả về kích thước ngăn xếp - O(1)
template <typename T>
int Stack<T>::getSize() const {
    return vec.getSize();
}

// Kiểm tra ngăn xếp có rỗng không - O(1)
template <typename T>
bool Stack<T>::isEmpty() const {
    return vec.isEmpty();
}

// Xóa toàn bộ phần tử trong ngăn xếp - O(N)
template <typename T>
void Stack<T>::clear() {
    vec.clear();
}

#endif // STACK_H
