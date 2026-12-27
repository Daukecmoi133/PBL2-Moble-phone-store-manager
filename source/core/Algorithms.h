/**
 * @file Algorithms.h
 * @brief Bộ thuật toán nền tảng tự cài đặt trong namespace `CoreAlgo` (thay thế hoàn toàn `<algorithm>`).
 *
 * Vai trò trong kiến trúc dự án:
 * - Cung cấp các phép toán cơ bản (`minVal`, `maxVal`, `clampVal`, `swapVal`, `reverse`, `find`,
 *   `contains`, `removeIf`) và thuật toán sắp xếp tổng quát `CoreAlgo::sort` dùng trên toàn dự án.
 * - `CoreAlgo::sort` sử dụng Hybrid Merge Sort + Insertion Sort:
 *   + Đảm bảo độ phức tạp O(N log N) trong mọi trường hợp (kể cả dữ liệu đã sắp hoặc ngược),
 *     bộ nhớ phụ O(N) được quản lý an toàn ngoại lệ bằng mẫu RAII `detail::BufferGuard`.
 *   + Chuyển sang Insertion Sort cho đoạn con <= 16 phần tử nhằm giảm chi phí đệ quy và tận dụng cache.
 *   + Bảo toàn tính ổn định (stable sort): giữ nguyên thứ tự tương đối của các phần tử bằng nhau.
 */

#ifndef CORE_ALGORITHMS_H
#define CORE_ALGORITHMS_H

#include "Vector.h"
#include <cstddef>
#include <string>
#include <utility>

namespace CoreAlgo {

// Trả về giá trị nhỏ hơn giữa a và b (ưu tiên a khi bằng nhau) - O(1)
template <typename T>
inline const T& minVal(const T& a, const T& b) {
    return (b < a) ? b : a;
}

// Trả về giá trị lớn hơn giữa a và b (ưu tiên a khi bằng nhau) - O(1)
template <typename T>
inline const T& maxVal(const T& a, const T& b) {
    return (a < b) ? b : a;
}

// Kẹp giá trị v vào trong đoạn [lo, hi] - O(1)
template <typename T>
inline const T& clampVal(const T& v, const T& lo, const T& hi) {
    if (v < lo) return lo;
    if (hi < v) return hi;
    return v;
}

// Hoán đổi hai phần tử bằng move semantics tránh sao chép thừa - O(1)
template <typename T>
inline void swapVal(T& a, T& b) {
    T tmp(std::move(a));
    a = std::move(b);
    b = std::move(tmp);
}

// Đảo ngược tại chỗ đoạn con trỏ [first, last) bằng kỹ thuật hai con trỏ - O(N) thời gian, O(1) bộ nhớ phụ
template <typename T>
inline void reverse(T* first, T* last) {
    if (first == nullptr || last == nullptr || first >= last) return;
    T* left = first;
    T* right = last - 1;
    while (left < right) {
        swapVal(*left, *right);
        ++left;
        --right;
    }
}

// Đảo ngược tại chỗ toàn bộ phần tử trong Vector<T> - O(N) thời gian, O(1) bộ nhớ phụ
template <typename T>
inline void reverse(Vector<T>& vec) {
    if (vec.getSize() > 1) {
        reverse(vec.begin(), vec.end());
    }
}

// Đảo ngược tại chỗ một chuỗi std::string - O(N) thời gian, O(1) bộ nhớ phụ
inline void reverseString(std::string& s) {
    if (s.size() <= 1) return;
    size_t left = 0;
    size_t right = s.size() - 1;
    while (left < right) {
        char tmp = s[left];
        s[left] = s[right];
        s[right] = tmp;
        ++left;
        --right;
    }
}

// Tìm kiếm tuyến tính phần tử đầu tiên bằng value trong [first, last), trả về last nếu không thấy - O(N)
template <typename T>
inline T* find(T* first, T* last, const T& value) {
    if (first == nullptr || last == nullptr) return last;
    for (T* it = first; it < last; ++it) {
        if (*it == value) return it;
    }
    return last;
}

// Tìm kiếm tuyến tính chỉ đọc trong đoạn [first, last) - O(N)
template <typename T>
inline const T* find(const T* first, const T* last, const T& value) {
    if (first == nullptr || last == nullptr) return last;
    for (const T* it = first; it < last; ++it) {
        if (*it == value) return it;
    }
    return last;
}

// Kiểm tra Vector có chứa giá trị value hay không (duyệt tuần tự) - O(N)
template <typename T>
inline bool contains(const Vector<T>& vec, const T& value) {
    for (int i = 0; i < vec.getSize(); ++i) {
        if (vec[i] == value) return true;
    }
    return false;
}

// Xóa tại chỗ mọi phần tử thỏa điều kiện pred bằng kỹ thuật 2 con trỏ nén mảng (trả về số phần tử đã xóa) - O(N)
template <typename T, typename Predicate>
inline int removeIf(Vector<T>& vec, Predicate pred) {
    int writeIdx = 0;
    const int n = vec.getSize();
    for (int i = 0; i < n; ++i) {
        if (!pred(vec[i])) {
            if (writeIdx != i) {
                vec[writeIdx] = std::move(vec[i]);
            }
            ++writeIdx;
        }
    }
    const int removed = n - writeIdx;
    if (removed > 0) {
        vec.resize(static_cast<size_t>(writeIdx));
    }
    return removed;
}

namespace detail {

/**
 * @brief Bộ bảo vệ RAII (Resource Acquisition Is Initialization) cho vùng nhớ tạm `aux`.
 * Tự động gọi `delete[] ptr` khi ra khỏi phạm vi (kể cả khi comparator/move ném ngoại lệ),
 * đảm bảo không bao giờ rò rỉ bộ nhớ trong `CoreAlgo::sort`.
 */
template <typename T>
struct BufferGuard {
    T* ptr;
    explicit BufferGuard(T* p) : ptr(p) {}
    ~BufferGuard() { delete[] ptr; }
    BufferGuard(const BufferGuard&) = delete;
    BufferGuard& operator=(const BufferGuard&) = delete;
};

// Sắp xếp chèn ổn định trên đoạn nhỏ [left, right] (tối ưu cho <= 16 phần tử nhờ chi phí vòng lặp thấp) - O(K^2)
template <typename T, typename Compare>
inline void insertionSortRange(T* arr, ptrdiff_t left, ptrdiff_t right, Compare comp) {
    for (ptrdiff_t i = left + 1; i <= right; ++i) {
        T key(std::move(arr[i]));
        ptrdiff_t j = i - 1;
        while (j >= left && comp(key, arr[j])) {
            arr[j + 1] = std::move(arr[j]);
            --j;
        }
        arr[j + 1] = std::move(key);
    }
}

// Đệ quy Hybrid Merge Sort + Insertion Sort ổn định trên đoạn [left, right] - O(N log N) thời gian, O(N) bộ nhớ phụ
template <typename T, typename Compare>
inline void mergeSortRec(T* arr, T* aux, ptrdiff_t left, ptrdiff_t right, Compare comp) {
    // Ngưỡng cắt 16 phần tử: chuyển sang Insertion Sort để giảm chi phí gọi đệ quy và tận dụng CPU cache
    if (right - left <= 15) {
        if (left < right) {
            insertionSortRange(arr, left, right, comp);
        }
        return;
    }
    const ptrdiff_t mid = left + (right - left) / 2;
    mergeSortRec(arr, aux, left, mid, comp);
    mergeSortRec(arr, aux, mid + 1, right, comp);

    // Tối ưu cắt sớm: bỏ qua bước trộn nếu hai nửa đã nối tiếp đúng thứ tự (đạt O(N) với mảng đã sắp)
    if (!comp(arr[mid + 1], arr[mid])) {
        return;
    }

    ptrdiff_t i = left;
    ptrdiff_t j = mid + 1;
    ptrdiff_t k = left;
    while (i <= mid && j <= right) {
        // Giữ tính ổn định (stable): khi hai phần tử tương đương (!comp(arr[j], arr[i])), luôn ưu tiên nửa trái
        if (!comp(arr[j], arr[i])) {
            aux[k++] = std::move(arr[i++]);
        } else {
            aux[k++] = std::move(arr[j++]);
        }
    }
    while (i <= mid) {
        aux[k++] = std::move(arr[i++]);
    }
    while (j <= right) {
        aux[k++] = std::move(arr[j++]);
    }
    for (ptrdiff_t idx = left; idx <= right; ++idx) {
        arr[idx] = std::move(aux[idx]);
    }
}

} // namespace detail

/**
 * @brief Sắp xếp ổn định đoạn `[first, last)` theo bộ so sánh `comp` (Hybrid Merge + Insertion Sort).
 *
 * Độ phức tạp: thời gian O(N log N) trong trường hợp trung bình & xấu nhất, O(N) khi đã sắp;
 * bộ nhớ phụ O(N) (cấp phát 1 lần duy nhất cho toàn bộ cây đệ quy và giải phóng qua RAII `BufferGuard`).
 */
template <typename T, typename Compare>
inline void sort(T* first, T* last, Compare comp) {
    if (first == nullptr || last == nullptr || last - first <= 1) return;
    const ptrdiff_t n = last - first;
    if (n <= 16) {
        detail::insertionSortRange(first, 0, n - 1, comp);
        return;
    }
    T* aux = new T[static_cast<size_t>(n)];
    detail::BufferGuard<T> guard(aux);
    detail::mergeSortRec(first, aux, 0, n - 1, comp);
}

// Sắp xếp ổn định đoạn [first, last) tăng dần theo operator< - O(N log N)
template <typename T>
inline void sort(T* first, T* last) {
    sort(first, last, [](const T& a, const T& b) { return a < b; });
}

// Sắp xếp ổn định toàn bộ Vector<T> theo bộ so sánh tùy chỉnh comp - O(N log N)
template <typename T, typename Compare>
inline void sort(Vector<T>& vec, Compare comp) {
    if (vec.getSize() > 1) {
        sort(vec.begin(), vec.end(), comp);
    }
}

// Sắp xếp ổn định toàn bộ Vector<T> tăng dần theo operator< - O(N log N)
template <typename T>
inline void sort(Vector<T>& vec) {
    if (vec.getSize() > 1) {
        sort(vec.begin(), vec.end());
    }
}

} // namespace CoreAlgo

#endif // CORE_ALGORITHMS_H
