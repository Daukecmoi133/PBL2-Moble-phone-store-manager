/**
 * @file BinaryHeap.h
 * @brief Cấu trúc Đống Nhị Phân (`BinaryHeap`) và thuật toán chọn Top-K (`selectTopK`) tự cài đặt.
 *
 * Vai trò trong kiến trúc dự án:
 * - Cung cấp hàng đợi ưu tiên (Priority Queue) lưu trữ dạng cây nhị phân hoàn chỉnh trên mảng `Vector<T>`.
 * - Phục vụ trực tiếp cho bài toán thống kê Top-K sản phẩm bán chạy/doanh thu cao trong `ReportService`
 *   mà không cần sắp xếp toàn bộ tập dữ liệu.
 * - Hỗ trợ thuật toán Floyd bottom-up heapify O(N) và chiến lược Min-Heap kích thước K đạt O(N log K).
 */

#ifndef BINARY_HEAP_H
#define BINARY_HEAP_H

#include "Vector.h"
#include <stdexcept>
#include <utility>

// Bộ so sánh mặc định cho Min-Heap (phần tử nhỏ hơn có độ ưu tiên cao hơn -> nằm gần đỉnh)
template <typename T>
struct HeapLess {
    bool operator()(const T& a, const T& b) const {
        return a < b;
    }
};

// Bộ so sánh mặc định cho Max-Heap (phần tử lớn hơn có độ ưu tiên cao hơn -> nằm gần đỉnh)
template <typename T>
struct HeapGreater {
    bool operator()(const T& a, const T& b) const {
        return b < a;
    }
};

/**
 * @brief Cấu trúc Đống Nhị Phân (Binary Heap) tự cài đặt trên nền `Vector<T>`.
 * @tparam T       Kiểu dữ liệu phần tử.
 * @tparam Compare Hàm tử so sánh mức ưu tiên (mặc định `HeapGreater<T>` -> Max-Heap).
 *
 * Quy ước: `comp(parent, child) == true` nghĩa là `parent` có độ ưu tiên cao hơn
 * và đứng gần gốc (`top()`) hơn `child`.
 *  - Với `HeapGreater<T>`: phần tử lớn nhất ở đỉnh (Max-Heap).
 *  - Với `HeapLess<T>`: phần tử nhỏ nhất ở đỉnh (Min-Heap).
 *
 * Độ phức tạp:
 * - `push`, `pop`, `extractTop`, `replaceTop`: O(log N).
 * - `top`, `getSize`, `isEmpty`: O(1).
 * - Khởi tạo từ `Vector<T>` bằng Floyd `heapify()`: O(N).
 */
template <typename T, typename Compare = HeapGreater<T>>
class BinaryHeap {
private:
    Vector<T> data; // Mảng biểu diễn cây nhị phân hoàn chỉnh: cha=(i-1)/2, con trái=2i+1, con phải=2i+2
    Compare comp;   // Bộ so sánh xác định thứ tự ưu tiên giữa cha và con

    // Vun đống từ dưới lên sau khi chèn phần tử ở cuối mảng - O(log N)
    void siftUp(int idx) {
        while (idx > 0) {
            int parent = (idx - 1) / 2;
            if (comp(data[idx], data[parent])) {
                T tmp(std::move(data[idx]));
                data[idx] = std::move(data[parent]);
                data[parent] = std::move(tmp);
                idx = parent;
            } else {
                break;
            }
        }
    }

    // Vun đống từ trên xuống sau khi thay đỉnh hoặc khi chạy heapify - O(log N)
    void siftDown(int idx) {
        const int n = data.getSize();
        while (true) {
            int best = idx;
            int left = 2 * idx + 1;
            int right = 2 * idx + 2;

            if (left < n && comp(data[left], data[best])) {
                best = left;
            }
            if (right < n && comp(data[right], data[best])) {
                best = right;
            }
            if (best == idx) break;

            T tmp(std::move(data[idx]));
            data[idx] = std::move(data[best]);
            data[best] = std::move(tmp);
            idx = best;
        }
    }

    // Thuật toán Floyd bottom-up heapify: vun xuống từ nút trong cuối cùng (n/2 - 1) về 0 - O(N)
    void heapify() {
        const int n = data.getSize();
        for (int i = n / 2 - 1; i >= 0; --i) {
            siftDown(i);
        }
    }

public:
    // Khởi tạo đống rỗng với bộ so sánh cmp - O(1)
    explicit BinaryHeap(Compare cmp = Compare())
        : data(), comp(cmp) {}

    // Xây dựng đống trực tiếp từ mảng có sẵn bằng thuật toán Floyd heapify - O(N)
    BinaryHeap(const Vector<T>& items, Compare cmp = Compare())
        : data(items), comp(cmp) {
        heapify();
    }

    // Cấp phát trước sức chứa cho mảng nền - O(cap) nếu mở rộng
    void reserve(size_t cap) {
        data.reserve(cap);
    }

    // Thêm bản sao phần tử vào đống và đẩy lên đúng vị trí - O(log N)
    void push(const T& item) {
        data.push_back(item);
        siftUp(data.getSize() - 1);
    }

    // Di chuyển phần tử rvalue vào đống và đẩy lên đúng vị trí - O(log N)
    void push(T&& item) {
        data.push_back(std::move(item));
        siftUp(data.getSize() - 1);
    }

    // Xóa phần tử đỉnh bằng cách đưa phần tử cuối lên gốc rồi siftDown - O(log N)
    void pop() {
        const int n = data.getSize();
        if (n <= 0) return;
        if (n == 1) {
            data.pop_back();
            return;
        }
        data[0] = std::move(data[n - 1]);
        data.pop_back();
        siftDown(0);
    }

    // Lấy và xóa phần tử đỉnh (ném std::runtime_error nếu rỗng) - O(log N)
    T extractTop() {
        if (data.isEmpty()) {
            throw std::runtime_error("BinaryHeap is empty");
        }
        T topVal(std::move(data[0]));
        pop();
        return topVal;
    }

    // Thay thế trực tiếp đỉnh bằng phần tử mới và chỉ siftDown 1 lần (tối ưu hơn pop + push cho Top-K) - O(log N)
    void replaceTop(const T& item) {
        if (data.isEmpty()) {
            push(item);
            return;
        }
        data[0] = item;
        siftDown(0);
    }

    // Phiên bản rvalue của replaceTop() - O(log N)
    void replaceTop(T&& item) {
        if (data.isEmpty()) {
            push(std::move(item));
            return;
        }
        data[0] = std::move(item);
        siftDown(0);
    }

    // Xem phần tử có độ ưu tiên cao nhất ở đỉnh (ném std::runtime_error nếu rỗng) - O(1)
    const T& top() const {
        if (data.isEmpty()) {
            throw std::runtime_error("BinaryHeap is empty");
        }
        return data[0];
    }

    int getSize() const { return data.getSize(); }
    size_t size() const { return data.size(); }
    bool isEmpty() const { return data.isEmpty(); }
    bool empty() const { return data.empty(); }
    void clear() { data.clear(); }
};

/**
 * @brief Lấy Top-K phần tử có độ ưu tiên cao nhất từ `items` theo thứ tự ưu tiên giảm dần.
 *
 * Chiến lược hai nhánh tối ưu:
 * - Khi `0 < topK < N`: duy trì Min-Heap kích thước tối đa K sao cho ứng viên yếu nhất
 *   của nhóm Top-K luôn ở đỉnh (`top()`). Mỗi phần tử mới tốt hơn đỉnh sẽ thay thế qua `replaceTop()`.
 *   Độ phức tạp: thời gian O(N log K), bộ nhớ phụ O(K).
 * - Khi `topK <= 0 || topK >= N`: xây Max-Heap toàn bộ bằng Floyd heapify O(N) rồi rút dần
 *   bằng `extractTop()` O(N log N) để trả về danh sách sắp xếp giảm dần đầy đủ.
 */
template <typename T, typename HigherPriorityComp>
inline Vector<T> selectTopK(const Vector<T>& items,
                            int topK,
                            HigherPriorityComp isHigherPriority) {
    const int n = items.getSize();
    if (n == 0) {
        return Vector<T>();
    }

    if (topK > 0 && topK < n) {
        // Đảo chiều bộ so sánh để tạo Min-Heap: phần tử yếu nhất trong K ứng viên nằm ở top()
        auto minComp = [&](const T& a, const T& b) {
            return isHigherPriority(b, a);
        };
        BinaryHeap<T, decltype(minComp)> minHeap(minComp);
        minHeap.reserve(static_cast<size_t>(topK));

        for (int i = 0; i < n; ++i) {
            if (minHeap.getSize() < topK) {
                minHeap.push(items[i]);
            } else if (isHigherPriority(items[i], minHeap.top())) {
                minHeap.replaceTop(items[i]);
            }
        }

        // Rút từ Min-Heap và ghi ngược từ cuối về đầu để kết quả theo thứ tự ưu tiên giảm dần
        Vector<T> result(static_cast<size_t>(topK), T());
        for (int i = topK - 1; i >= 0; --i) {
            result[static_cast<size_t>(i)] = minHeap.extractTop();
        }
        return result;
    }

    // Trường hợp lấy toàn bộ: Floyd heapify O(N) + rút lần lượt N phần tử O(N log N)
    BinaryHeap<T, HigherPriorityComp> maxHeap(items, isHigherPriority);
    Vector<T> result(static_cast<size_t>(n), T());
    for (int i = 0; i < n; ++i) {
        result[static_cast<size_t>(i)] = maxHeap.extractTop();
    }
    return result;
}

#endif // BINARY_HEAP_H
