/**
 * @file Vector.h
 * @brief Cấu trúc dữ liệu mảng động tổng quát `Vector<T>` tự cài đặt (thay thế `std::vector`).
 *
 * Vai trò trong kiến trúc dự án:
 * - Là cấu trúc lưu trữ liên tiếp nền tảng xuyên suốt dự án (Repositories, Services, UI,
 *   Stack, BinaryHeap, kết quả duyệt cây AVL và bảng băm HashTable).
 * - Cài đặt đầy đủ Rule of Five (Copy/Move Constructor, Copy/Move Assignment, Destructor)
 *   với tăng trưởng hình học (nhân đôi sức chứa) cho `push_back` O(1) khấu hao.
 * - Xử lý an toàn lỗi tự tham chiếu (self-aliasing) khi gọi `v.push_back(v[i])` lúc cần cấp phát lại.
 */

#ifndef VECTOR_H
#define VECTOR_H

#include <cstddef>
#include <initializer_list>
#include <iostream>
#include <stdexcept>
#include <utility>

/**
 * @brief Mảng động tự co giãn vùng nhớ theo cấp số nhân (hệ số 2).
 * @tparam T Kiểu dữ liệu phần tử (yêu cầu khởi tạo mặc định và gán/di chuyển được).
 *
 * Độ phức tạp chính:
 * - Truy xuất ngẫu nhiên (`operator[]`, `at`, `front`, `back`): O(1).
 * - Thêm cuối (`push_back`, `emplace_back`): O(1) khấu hao, O(N) khi cần `reallocate`.
 * - Xóa cuối (`pop_back`): O(1); xóa vị trí bất kỳ (`removeAt`, `erase`): O(N).
 * - Bộ nhớ: O(capacity), với capacity < 2 * N sau các lần mở rộng.
 */
template <typename T>
class Vector {
private:
    T* buffer;      // Con trỏ quản lý mảng vùng nhớ động liên tiếp chứa các phần tử
    int count;      // Số lượng phần tử thực tế đang lưu trữ
    int capacity;   // Sức chứa tối đa hiện tại trước khi phải cấp phát lại

    // Cấp phát vùng nhớ mới có sức chứa newCapacity và di chuyển dữ liệu cũ sang - O(N) thời gian, O(newCapacity) bộ nhớ
    void reallocate(int newCapacity);

public:
    Vector();                                            // Hàm dựng mặc định (capacity = 8) - O(1)
    explicit Vector(int initCapacity);                   // Hàm dựng với sức chứa chỉ định - O(initCapacity)
    Vector(size_t n, const T& fillVal);                  // Hàm dựng n phần tử khởi tạo bằng fillVal - O(n)
    Vector(std::initializer_list<T> init);               // Hàm dựng từ danh sách khởi tạo {...} - O(N)
    Vector(const Vector& other);                         // Copy Constructor (sao chép sâu - Rule of Five) - O(N)
    Vector(Vector&& other) noexcept;                     // Move Constructor (chuyển quyền sở hữu - Rule of Five) - O(1)
    ~Vector();                                           // Destructor giải phóng buffer (Rule of Five) - O(N)

    Vector& operator=(const Vector& other);              // Toán tử gán sao chép sâu (Rule of Five) - O(N)
    Vector& operator=(Vector&& other) noexcept;          // Toán tử gán di chuyển (Rule of Five) - O(1)

    void reserve(size_t newCap);                         // Cấp phát trước sức chứa tối thiểu newCap - O(N) nếu mở rộng
    void resize(size_t newSize, const T& fillVal = T()); // Thay đổi số lượng phần tử hiện tại - O(N)

    void push_back(const T& item);                       // Thêm lvalue vào cuối (chống self-aliasing) - O(1) khấu hao
    void push_back(T&& item);                            // Thêm rvalue vào cuối bằng move (chống self-aliasing) - O(1) khấu hao
    template <typename... Args>
    T& emplace_back(Args&&... args);                     // Khởi tạo trực tiếp phần tử và thêm vào cuối - O(1) khấu hao
    void pop_back();                                     // Xóa phần tử cuối và đặt lại giá trị mặc định - O(1)

    T& operator[](size_t index);                         // Truy xuất không kiểm tra biên (cho phép sửa) - O(1)
    const T& operator[](size_t index) const;             // Truy xuất không kiểm tra biên (chỉ đọc) - O(1)

    T& at(size_t index);                                 // Truy xuất có kiểm tra biên, ném out_of_range - O(1)
    const T& at(size_t index) const;                     // Truy xuất chỉ đọc có kiểm tra biên - O(1)

    T& front();                                          // Tham chiếu phần tử đầu tiên - O(1)
    const T& front() const;
    T& back();                                           // Tham chiếu phần tử cuối cùng - O(1)
    const T& back() const;

    T* data();                                           // Con trỏ thô tới vùng nhớ phần tử - O(1)
    const T* data() const;

    bool removeAt(int index);                            // Xóa phần tử theo chỉ số, dồn trái phần sau - O(N)
    T* erase(T* pos);                                    // Xóa phần tử tại con trỏ pos - O(N)
    T* erase(T* first, T* last);                         // Xóa đoạn [first, last) - O(N)
    void clear();                                        // Xóa toàn bộ phần tử (giữ nguyên capacity) - O(N)

    int getSize() const;                                 // Trả về số lượng phần tử (kiểu int) - O(1)
    size_t size() const;                                 // Trả về số lượng phần tử (tương thích size_t) - O(1)
    int getCapacity() const;                             // Trả về sức chứa hiện tại - O(1)
    bool isEmpty() const;                                // Kiểm tra rỗng - O(1)
    bool empty() const;                                  // Kiểm tra rỗng (tương thích STL) - O(1)

    T* begin();                                          // Iterator con trỏ đầu (hỗ trợ range-based for) - O(1)
    const T* begin() const;
    T* end();                                            // Iterator con trỏ sau phần tử cuối - O(1)
    const T* end() const;

    bool operator==(const Vector& other) const;          // So sánh bằng theo từng phần tử - O(N)
    bool operator!=(const Vector& other) const;          // So sánh khác - O(N)
};

// ================= CÀI ĐẶT PHƯƠNG THỨC =================

// Cấp phát mảng mới và di chuyển (std::move) toàn bộ phần tử hiện có sang vùng nhớ mới - O(N)
template <typename T>
void Vector<T>::reallocate(int newCapacity) {
    if (newCapacity < count) newCapacity = count;
    if (newCapacity <= 0) newCapacity = 1;

    T* newData = new T[newCapacity];
    for (int i = 0; i < count; ++i) {
        newData[i] = std::move(buffer[i]);
    }
    delete[] buffer;
    buffer = newData;
    capacity = newCapacity;
}

// Hàm dựng mặc định: cấp phát sẵn 8 ô nhớ - O(1)
template <typename T>
Vector<T>::Vector() : count(0), capacity(8) {
    buffer = new T[capacity];
}

// Hàm dựng với sức chứa khởi tạo ban đầu - O(initCapacity)
template <typename T>
Vector<T>::Vector(int initCapacity)
    : count(0), capacity(initCapacity > 0 ? initCapacity : 8) {
    buffer = new T[capacity];
}

// Hàm dựng gồm n phần tử có cùng giá trị fillVal - O(n)
template <typename T>
Vector<T>::Vector(size_t n, const T& fillVal)
    : count(static_cast<int>(n)), capacity(n > 0 ? static_cast<int>(n) : 8) {
    buffer = new T[capacity];
    for (int i = 0; i < count; ++i) {
        buffer[i] = fillVal;
    }
}

// Hàm dựng từ danh sách khởi tạo {...} - O(N)
template <typename T>
Vector<T>::Vector(std::initializer_list<T> init)
    : count(static_cast<int>(init.size())),
      capacity(init.size() > 0 ? static_cast<int>(init.size()) : 8) {
    buffer = new T[capacity];
    int i = 0;
    for (const T& item : init) {
        buffer[i++] = item;
    }
}

// Copy Constructor (Rule of Five): cấp phát mảng độc lập và sao chép sâu từng phần tử - O(N)
template <typename T>
Vector<T>::Vector(const Vector& other)
    : count(other.count), capacity(other.capacity > 0 ? other.capacity : 8) {
    if (count > capacity) count = capacity;
    buffer = new T[capacity];
    for (int i = 0; i < count; ++i) {
        buffer[i] = other.buffer[i];
    }
}

// Move Constructor (Rule of Five): chuyển quyền sở hữu con trỏ buffer trong O(1), tránh sao chép
template <typename T>
Vector<T>::Vector(Vector&& other) noexcept
    : buffer(other.buffer), count(other.count), capacity(other.capacity) {
    other.buffer = nullptr;
    other.count = 0;
    other.capacity = 0;
}

// Destructor (Rule of Five): giải phóng vùng nhớ động - O(N)
template <typename T>
Vector<T>::~Vector() {
    delete[] buffer;
}

// Toán tử gán sao chép (Rule of Five): cấp phát mảng mới trước khi xóa mảng cũ để đảm bảo an toàn ngoại lệ - O(N)
template <typename T>
Vector<T>& Vector<T>::operator=(const Vector& other) {
    if (this != &other) {
        int newCap = other.capacity > 0 ? other.capacity : 8;
        int newCount = other.count;
        if (newCount > newCap) newCount = newCap;
        T* newBuf = new T[newCap];
        for (int i = 0; i < newCount; ++i) {
            newBuf[i] = other.buffer[i];
        }
        delete[] buffer;
        buffer = newBuf;
        count = newCount;
        capacity = newCap;
    }
    return *this;
}

// Toán tử gán di chuyển (Rule of Five): giải phóng vùng nhớ hiện tại và tiếp nhận buffer từ other - O(1)
template <typename T>
Vector<T>& Vector<T>::operator=(Vector&& other) noexcept {
    if (this != &other) {
        delete[] buffer;
        buffer = other.buffer;
        count = other.count;
        capacity = other.capacity;

        other.buffer = nullptr;
        other.count = 0;
        other.capacity = 0;
    }
    return *this;
}

// Cấp phát trước sức chứa tối thiểu newCap để tránh nhiều lần reallocate liên tiếp - O(N)
template <typename T>
void Vector<T>::reserve(size_t newCap) {
    const int target = static_cast<int>(newCap);
    if (target > capacity) {
        reallocate(target);
    }
}

// Thay đổi kích thước logic: thu gọn thì đặt lại phần dư về T(), mở rộng thì nhân đôi capacity - O(N)
template <typename T>
void Vector<T>::resize(size_t newSize, const T& fillVal) {
    const int target = static_cast<int>(newSize);
    if (target < 0) return;
    if (target <= count) {
        for (int i = target; i < count; ++i) {
            buffer[i] = T();
        }
        count = target;
        return;
    }
    if (target > capacity) {
        int newCap = capacity > 0 ? capacity : 8;
        while (newCap < target) {
            newCap *= 2;
        }
        reallocate(newCap);
    }
    for (int i = count; i < target; ++i) {
        buffer[i] = fillVal;
    }
    count = target;
}

// Thêm phần tử lvalue vào cuối mảng - O(1) khấu hao, O(N) khi mở rộng gấp đôi sức chứa
template <typename T>
void Vector<T>::push_back(const T& item) {
    if (count >= capacity) {
        // Sao lưu item trước khi reallocate() giải phóng mảng cũ, phòng trường hợp self-aliasing (VD: v.push_back(v[0]))
        T copy(item);
        reallocate(capacity > 0 ? capacity * 2 : 8);
        buffer[count++] = std::move(copy);
        return;
    }
    buffer[count++] = item;
}

// Thêm phần tử rvalue vào cuối mảng - O(1) khấu hao, O(N) khi mở rộng
template <typename T>
void Vector<T>::push_back(T&& item) {
    if (count >= capacity) {
        // Di chuyển item ra biến cục bộ trước khi reallocate() tránh tham chiếu treo khi self-aliasing
        T movedItem(std::move(item));
        reallocate(capacity > 0 ? capacity * 2 : 8);
        buffer[count++] = std::move(movedItem);
        return;
    }
    buffer[count++] = std::move(item);
}

// Khởi tạo đối tượng từ danh sách tham số (perfect forwarding) rồi thêm vào cuối - O(1) khấu hao
template <typename T>
template <typename... Args>
T& Vector<T>::emplace_back(Args&&... args) {
    // Khởi tạo trước khi reallocate() phòng trường hợp tham số args tham chiếu vào phần tử đang nằm trong buffer
    T val(std::forward<Args>(args)...);
    if (count >= capacity) {
        reallocate(capacity > 0 ? capacity * 2 : 8);
    }
    buffer[count] = std::move(val);
    return buffer[count++];
}

// Xóa phần tử cuối và giải phóng tài nguyên bên trong nó bằng T() - O(1)
template <typename T>
void Vector<T>::pop_back() {
    if (count > 0) {
        buffer[count - 1] = T();
        --count;
    }
}

// Truy xuất phần tử theo chỉ số không kiểm tra biên - O(1)
template <typename T>
T& Vector<T>::operator[](size_t index) {
    return buffer[index];
}

// Truy xuất phần tử chỉ đọc theo chỉ số không kiểm tra biên - O(1)
template <typename T>
const T& Vector<T>::operator[](size_t index) const {
    return buffer[index];
}

// Truy xuất phần tử có kiểm tra biên, ném std::out_of_range nếu không hợp lệ - O(1)
template <typename T>
T& Vector<T>::at(size_t index) {
    if (index >= static_cast<size_t>(count)) {
        throw std::out_of_range("Vector index out of range");
    }
    return buffer[index];
}

// Truy xuất phần tử chỉ đọc có kiểm tra biên - O(1)
template <typename T>
const T& Vector<T>::at(size_t index) const {
    if (index >= static_cast<size_t>(count)) {
        throw std::out_of_range("Vector index out of range");
    }
    return buffer[index];
}

// Truy xuất phần tử đầu tiên (ném std::out_of_range nếu rỗng) - O(1)
template <typename T>
T& Vector<T>::front() {
    if (count <= 0) {
        throw std::out_of_range("Vector is empty");
    }
    return buffer[0];
}

// Truy xuất phần tử đầu tiên chỉ đọc - O(1)
template <typename T>
const T& Vector<T>::front() const {
    if (count <= 0) {
        throw std::out_of_range("Vector is empty");
    }
    return buffer[0];
}

// Truy xuất phần tử cuối cùng (ném std::out_of_range nếu rỗng) - O(1)
template <typename T>
T& Vector<T>::back() {
    if (count <= 0) {
        throw std::out_of_range("Vector is empty");
    }
    return buffer[count - 1];
}

// Truy xuất phần tử cuối cùng chỉ đọc - O(1)
template <typename T>
const T& Vector<T>::back() const {
    if (count <= 0) {
        throw std::out_of_range("Vector is empty");
    }
    return buffer[count - 1];
}

// Trả về con trỏ thô tới mảng dữ liệu liên tiếp - O(1)
template <typename T>
T* Vector<T>::data() {
    return buffer;
}

template <typename T>
const T* Vector<T>::data() const {
    return buffer;
}

// Xóa phần tử tại vị trí index và dịch trái các phần tử phía sau bằng move - O(N)
template <typename T>
bool Vector<T>::removeAt(int index) {
    if (index < 0 || index >= count) {
        return false;
    }
    for (int i = index; i < count - 1; ++i) {
        buffer[i] = std::move(buffer[i + 1]);
    }
    buffer[count - 1] = T();
    --count;
    return true;
}

// Xóa phần tử tại vị trí con trỏ pos và trả về iterator tới phần tử kế tiếp - O(N)
template <typename T>
T* Vector<T>::erase(T* pos) {
    if (buffer == nullptr || pos == nullptr || pos < buffer || pos >= buffer + count) {
        return buffer ? (buffer + count) : nullptr;
    }
    const int idx = static_cast<int>(pos - buffer);
    for (int i = idx; i < count - 1; ++i) {
        buffer[i] = std::move(buffer[i + 1]);
    }
    buffer[count - 1] = T();
    --count;
    return buffer + idx;
}

// Xóa đoạn phần tử [first, last) và dồn phần còn lại sang trái trong một lượt duyệt - O(N)
template <typename T>
T* Vector<T>::erase(T* first, T* last) {
    if (buffer == nullptr || first == nullptr || last == nullptr) {
        return buffer ? (buffer + count) : nullptr;
    }
    if (first < buffer) first = buffer;
    if (last > buffer + count) last = buffer + count;
    if (first >= last) return first;

    const int startIdx = static_cast<int>(first - buffer);
    const int removeCount = static_cast<int>(last - first);
    for (int i = startIdx; i + removeCount < count; ++i) {
        buffer[i] = std::move(buffer[i + removeCount]);
    }
    for (int i = count - removeCount; i < count; ++i) {
        buffer[i] = T();
    }
    count -= removeCount;
    return buffer + startIdx;
}

// Đặt lại toàn bộ phần tử về mặc định và đưa count = 0 (giữ nguyên capacity đã cấp phát) - O(N)
template <typename T>
void Vector<T>::clear() {
    if (buffer != nullptr) {
        for (int i = 0; i < count; ++i) {
            buffer[i] = T();
        }
    }
    count = 0;
}

template <typename T>
int Vector<T>::getSize() const {
    return count;
}

template <typename T>
size_t Vector<T>::size() const {
    return static_cast<size_t>(count);
}

template <typename T>
int Vector<T>::getCapacity() const {
    return capacity;
}

template <typename T>
bool Vector<T>::isEmpty() const {
    return count == 0;
}

template <typename T>
bool Vector<T>::empty() const {
    return count == 0;
}

template <typename T>
T* Vector<T>::begin() {
    return buffer;
}

template <typename T>
const T* Vector<T>::begin() const {
    return buffer;
}

template <typename T>
T* Vector<T>::end() {
    return buffer ? (buffer + count) : nullptr;
}

template <typename T>
const T* Vector<T>::end() const {
    return buffer ? (buffer + count) : nullptr;
}

// So sánh bằng giữa hai Vector theo kích thước và từng phần tử tương ứng - O(N)
template <typename T>
bool Vector<T>::operator==(const Vector& other) const {
    if (count != other.count) return false;
    for (int i = 0; i < count; ++i) {
        if (!(buffer[i] == other.buffer[i])) return false;
    }
    return true;
}

// So sánh khác giữa hai Vector - O(N)
template <typename T>
bool Vector<T>::operator!=(const Vector& other) const {
    return !(*this == other);
}

#endif // VECTOR_H
