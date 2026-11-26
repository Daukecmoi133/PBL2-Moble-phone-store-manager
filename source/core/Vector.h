#ifndef VECTOR_H
#define VECTOR_H

#include <cstddef>
#include <initializer_list>
#include <iostream>
#include <stdexcept>
#include <utility>

// Template : dùng để tái sử dụng cho nhiều kiểu dữ liệu khác nhau (mảng động)
template <typename T>
class Vector {
private:
    T* buffer;      // Con trỏ quản lý vùng nhớ động chứa các phần tử
    int count;      // Số lượng phần tử hiện có trong Vector
    int capacity;   // Sức chứa tối đa hiện tại trước khi cần cấp phát lại

    void reallocate(int newCapacity); // Hàm thay đổi sức chứa vùng nhớ của Vector

public:
    Vector(); // Hàm dựng mặc định
    explicit Vector(int initCapacity); // Hàm dựng với sức chứa khởi tạo ban đầu
    Vector(size_t n, const T& fillVal); // Hàm dựng gồm n phần tử có giá trị fillVal
    Vector(std::initializer_list<T> init); // Hàm dựng từ danh sách khởi tạo {...}
    Vector(const Vector& other); // Hàm sao chép sâu - lvalue
    Vector(Vector&& other) noexcept; // Hàm di chuyển vùng nhớ - rvalue
    ~Vector(); // Hàm hủy giải phóng bộ nhớ động

    Vector& operator=(const Vector& other); // Overloading toán tử gán sao chép - lvalue
    Vector& operator=(Vector&& other) noexcept; // Overloading toán tử gán di chuyển - rvalue

    void reserve(size_t newCap); // Cấp phát trước sức chứa tối thiểu newCap
    void resize(size_t newSize, const T& fillVal = T()); // Thay đổi số lượng phần tử

    void push_back(const T& item); // Hàm thêm phần tử vào cuối Vector - lvalue
    void push_back(T&& item); // Hàm thêm phần tử vào cuối Vector - rvalue
    template <typename... Args>
    T& emplace_back(Args&&... args); // Khởi tạo và thêm phần tử vào cuối Vector
    void pop_back(); // Hàm xóa phần tử ở cuối Vector

    T& operator[](size_t index); // Overloading toán tử [] cho phép sửa dữ liệu
    const T& operator[](size_t index) const; // Overloading toán tử [] chỉ đọc dữ liệu

    T& at(size_t index); // Hàm truy xuất phần tử có kiểm tra biên (ném ngoại lệ out_of_range)
    const T& at(size_t index) const; // Hàm truy xuất phần tử chỉ đọc có kiểm tra biên

    T& front(); // Phần tử đầu tiên
    const T& front() const;
    T& back(); // Phần tử cuối cùng
    const T& back() const;

    T* data(); // Con trỏ thô tới vùng nhớ phần tử
    const T* data() const;

    bool removeAt(int index); // Hàm xóa phần tử tại vị trí index
    T* erase(T* pos); // Xóa phần tử tại vị trí con trỏ pos
    T* erase(T* first, T* last); // Xóa đoạn [first, last)
    void clear(); // Hàm xóa toàn bộ dữ liệu trong Vector

    int getSize() const; // Hàm trả về số lượng phần tử có trong Vector
    size_t size() const; // Hàm trả về số lượng phần tử (tương thích size_t)
    int getCapacity() const; // Hàm trả về sức chứa của Vector
    bool isEmpty() const; // Hàm kiểm tra Vector có rỗng hay không
    bool empty() const; // Hàm kiểm tra Vector có rỗng hay không

    T* begin(); // Hàm trả về con trỏ tới phần tử đầu tiên (cho phép sửa)
    const T* begin() const; // Hàm trả về con trỏ tới phần tử đầu tiên (chỉ đọc)
    T* end(); // Hàm trả về con trỏ tới vị trí sau phần tử cuối cùng (cho phép sửa)
    const T* end() const; // Hàm trả về con trỏ tới vị trí sau phần tử cuối cùng (chỉ đọc)

    bool operator==(const Vector& other) const;
    bool operator!=(const Vector& other) const;
};

// ================= IMPLEMENTATION =================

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

template <typename T>
Vector<T>::Vector() : count(0), capacity(8) {
    buffer = new T[capacity];
}

template <typename T>
Vector<T>::Vector(int initCapacity)
    : count(0), capacity(initCapacity > 0 ? initCapacity : 8) {
    buffer = new T[capacity];
}

template <typename T>
Vector<T>::Vector(size_t n, const T& fillVal)
    : count(static_cast<int>(n)), capacity(n > 0 ? static_cast<int>(n) : 8) {
    buffer = new T[capacity];
    for (int i = 0; i < count; ++i) {
        buffer[i] = fillVal;
    }
}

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

template <typename T>
Vector<T>::Vector(const Vector& other)
    : count(other.count), capacity(other.capacity > 0 ? other.capacity : 8) {
    if (count > capacity) count = capacity;
    buffer = new T[capacity];
    for (int i = 0; i < count; ++i) {
        buffer[i] = other.buffer[i];
    }
}

template <typename T>
Vector<T>::Vector(Vector&& other) noexcept
    : buffer(other.buffer), count(other.count), capacity(other.capacity) {
    other.buffer = nullptr;
    other.count = 0;
    other.capacity = 0;
}

template <typename T>
Vector<T>::~Vector() {
    delete[] buffer;
}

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

template <typename T>
void Vector<T>::reserve(size_t newCap) {
    const int target = static_cast<int>(newCap);
    if (target > capacity) {
        reallocate(target);
    }
}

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

template <typename T>
void Vector<T>::push_back(const T& item) {
    if (count >= capacity) {
        // Sao lưu item trước khi reallocate() giải phóng mảng cũ (tránh self-aliasing như v.push_back(v[0]))
        T copy(item);
        reallocate(capacity > 0 ? capacity * 2 : 8);
        buffer[count++] = std::move(copy);
        return;
    }
    buffer[count++] = item;
}

template <typename T>
void Vector<T>::push_back(T&& item) {
    if (count >= capacity) {
        T movedItem(std::move(item));
        reallocate(capacity > 0 ? capacity * 2 : 8);
        buffer[count++] = std::move(movedItem);
        return;
    }
    buffer[count++] = std::move(item);
}

template <typename T>
template <typename... Args>
T& Vector<T>::emplace_back(Args&&... args) {
    T val(std::forward<Args>(args)...);
    if (count >= capacity) {
        reallocate(capacity > 0 ? capacity * 2 : 8);
    }
    buffer[count] = std::move(val);
    return buffer[count++];
}

template <typename T>
void Vector<T>::pop_back() {
    if (count > 0) {
        buffer[count - 1] = T();
        --count;
    }
}

template <typename T>
T& Vector<T>::operator[](size_t index) {
    return buffer[index];
}

template <typename T>
const T& Vector<T>::operator[](size_t index) const {
    return buffer[index];
}

template <typename T>
T& Vector<T>::at(size_t index) {
    if (index >= static_cast<size_t>(count)) {
        throw std::out_of_range("Vector index out of range");
    }
    return buffer[index];
}

template <typename T>
const T& Vector<T>::at(size_t index) const {
    if (index >= static_cast<size_t>(count)) {
        throw std::out_of_range("Vector index out of range");
    }
    return buffer[index];
}

template <typename T>
T& Vector<T>::front() {
    if (count <= 0) {
        throw std::out_of_range("Vector is empty");
    }
    return buffer[0];
}

template <typename T>
const T& Vector<T>::front() const {
    if (count <= 0) {
        throw std::out_of_range("Vector is empty");
    }
    return buffer[0];
}

template <typename T>
T& Vector<T>::back() {
    if (count <= 0) {
        throw std::out_of_range("Vector is empty");
    }
    return buffer[count - 1];
}

template <typename T>
const T& Vector<T>::back() const {
    if (count <= 0) {
        throw std::out_of_range("Vector is empty");
    }
    return buffer[count - 1];
}

template <typename T>
T* Vector<T>::data() {
    return buffer;
}

template <typename T>
const T* Vector<T>::data() const {
    return buffer;
}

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

template <typename T>
bool Vector<T>::operator==(const Vector& other) const {
    if (count != other.count) return false;
    for (int i = 0; i < count; ++i) {
        if (!(buffer[i] == other.buffer[i])) return false;
    }
    return true;
}

template <typename T>
bool Vector<T>::operator!=(const Vector& other) const {
    return !(*this == other);
}

#endif // VECTOR_H
