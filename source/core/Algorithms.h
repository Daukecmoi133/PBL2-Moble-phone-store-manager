#ifndef CORE_ALGORITHMS_H
#define CORE_ALGORITHMS_H

#include "Vector.h"
#include <cstddef>
#include <string>
#include <utility>

// Các thuật toán tự cài đặt (thay thế hoàn toàn <algorithm>)
namespace CoreAlgo {

template <typename T>
inline const T& minVal(const T& a, const T& b) {
    return (b < a) ? b : a;
}

template <typename T>
inline const T& maxVal(const T& a, const T& b) {
    return (a < b) ? b : a;
}

template <typename T>
inline const T& clampVal(const T& v, const T& lo, const T& hi) {
    if (v < lo) return lo;
    if (hi < v) return hi;
    return v;
}

template <typename T>
inline void swapVal(T& a, T& b) {
    T tmp(std::move(a));
    a = std::move(b);
    b = std::move(tmp);
}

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

template <typename T>
inline void reverse(Vector<T>& vec) {
    if (vec.getSize() > 1) {
        reverse(vec.begin(), vec.end());
    }
}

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

template <typename T>
inline T* find(T* first, T* last, const T& value) {
    if (first == nullptr || last == nullptr) return last;
    for (T* it = first; it < last; ++it) {
        if (*it == value) return it;
    }
    return last;
}

template <typename T>
inline const T* find(const T* first, const T* last, const T& value) {
    if (first == nullptr || last == nullptr) return last;
    for (const T* it = first; it < last; ++it) {
        if (*it == value) return it;
    }
    return last;
}

template <typename T>
inline bool contains(const Vector<T>& vec, const T& value) {
    for (int i = 0; i < vec.getSize(); ++i) {
        if (vec[i] == value) return true;
    }
    return false;
}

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

template <typename T>
struct BufferGuard {
    T* ptr;
    explicit BufferGuard(T* p) : ptr(p) {}
    ~BufferGuard() { delete[] ptr; }
    BufferGuard(const BufferGuard&) = delete;
    BufferGuard& operator=(const BufferGuard&) = delete;
};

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

template <typename T, typename Compare>
inline void mergeSortRec(T* arr, T* aux, ptrdiff_t left, ptrdiff_t right, Compare comp) {
    if (right - left <= 15) {
        if (left < right) {
            insertionSortRange(arr, left, right, comp);
        }
        return;
    }
    const ptrdiff_t mid = left + (right - left) / 2;
    mergeSortRec(arr, aux, left, mid, comp);
    mergeSortRec(arr, aux, mid + 1, right, comp);

    // Tối ưu khi hai nửa đã có thứ tự
    if (!comp(arr[mid + 1], arr[mid])) {
        return;
    }

    ptrdiff_t i = left;
    ptrdiff_t j = mid + 1;
    ptrdiff_t k = left;
    while (i <= mid && j <= right) {
        // Giữ tính ổn định (stable): khi bằng nhau (!comp(arr[j], arr[i])), ưu tiên nửa trái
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

// Sắp xếp ổn định O(N log N) (Merge Sort lai Insertion Sort cho đoạn nhỏ)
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

template <typename T>
inline void sort(T* first, T* last) {
    sort(first, last, [](const T& a, const T& b) { return a < b; });
}

template <typename T, typename Compare>
inline void sort(Vector<T>& vec, Compare comp) {
    if (vec.getSize() > 1) {
        sort(vec.begin(), vec.end(), comp);
    }
}

template <typename T>
inline void sort(Vector<T>& vec) {
    if (vec.getSize() > 1) {
        sort(vec.begin(), vec.end());
    }
}

} // namespace CoreAlgo

#endif // CORE_ALGORITHMS_H
