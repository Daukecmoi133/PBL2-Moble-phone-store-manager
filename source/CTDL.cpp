/**
 * @file CTDL.cpp
 * @brief Tệp nguyên mẫu cấu trúc dữ liệu phiên bản cũ (lịch sử/tham khảo).
 *
 * Lưu ý kiến trúc dự án:
 * - Đây là tệp bản cũ từ giai đoạn đầu thiết kế, sử dụng con trỏ tổng quát `void*`
 *   và cấp phát bộ nhớ kiểu C (`malloc`/`free`), chưa hỗ trợ an toàn kiểu (type-safety)
 *   và chưa cài đặt đầy đủ các cấu trúc (Queue, BST, Heap, HashTable::insert).
 * - Hệ thống hiện tại KHÔNG biên dịch tệp này vào bản chạy chính thức mà sử dụng
 *   bộ template C++ chuẩn hóa trong thư mục `source/core/` (`Vector.h`, `LinkedList.h`,
 *   `Stack.h`, `Queue.h`, `AVL.h`, `BinaryHeap.h`, `HashTable.h`, `HashSet.h`, `Algorithms.h`).
 */

#include <iostream>
using namespace std;

typedef int Position;

// =============== LINKED LIST (BẢN CŨ DÙNG void*) ==============
/**
 * @brief Node danh sách liên kết đôi bản nguyên mẫu, lưu con trỏ dữ liệu không định kiểu `void*`.
 */
struct Node {
    void *data;
    Node* prev;
    Node* next;

    // Khởi tạo Node độc lập - O(1)
    Node(void *data) : data(data), prev(nullptr), next(nullptr) {}
    // Khởi tạo Node kèm liên kết trước/sau - O(1)
    Node(void *data, Node* prev, Node* next) : data(data), prev(prev), next(next) {};

    // Kiểm tra có Node kế tiếp hay không - O(1)
    bool hasNext() {
        return next != nullptr;
    }

    // Kiểm tra có Node liền trước hay không - O(1)
    bool hasPrev() {
        return prev != nullptr;
    }

    // Trả về con trỏ Node kế tiếp - O(1)
    Node *getNext() {
        return next;
    }

    // Trả về con trỏ Node liền trước - O(1)
    Node *getPrev() {
        return prev;
    }

    // Trả về con trỏ dữ liệu lưu trong Node - O(1)
    void *getData() {
        return data;
    }

    // So sánh địa chỉ dữ liệu của Node hiện tại với con trỏ truyền vào - O(1)
    bool isExist(void *data) {
        if (data == nullptr || this->data == nullptr) {
            return false;
        }
        if (data == this->data) {
            return true;
        }
        return false;
    }

    // Xóa Node kế tiếp ngay sau Node hiện tại và nối lại liên kết đôi - O(1)
    bool deleteNext(void *data) {
        if (next == nullptr) {
            return false;
        }
        Node* temp = next;
        next = next->next;
        if (next != nullptr) {
            next->prev = this;
        }
        delete temp;
        return true;
    }
};
typedef Node* LinkedList;
// =============== VECTOR (BẢN CŨ DÙNG void**) ==============
/**
 * @brief Mảng động bản nguyên mẫu chứa các con trỏ `void*`, tự nhân đôi sức chứa khi đầy.
 */
struct Vector {
    void **data;
    int size;
    int capacity;

    // Khởi tạo mảng con trỏ với sức chứa ban đầu - O(1)
    Vector(int capacity = 10) : size(0), capacity(capacity) {
        data = new void*[capacity];
    }

    // Giải phóng mảng con trỏ (không giải phóng đối tượng mà void* trỏ tới) - O(1)
    ~Vector() {
        delete[] data;
    }

    // Thêm phần tử vào cuối mảng động; nhân đôi capacity khi đầy - O(1) khấu hao, O(N) xấu nhất
    void push_back(void *item) {
        if (size == capacity) {
            capacity *= 2;
            void **newData = new void*[capacity];
            for (int i = 0; i < size; i++) {
                newData[i] = data[i];
            }
            delete[] data;
            data = newData;
        }
        data[size++] = item;
    }

    // Giảm kích thước mảng đi 1 phần tử ở cuối - O(1)
    void pop_back() {
        if (size > 0) {
            size--;
        }
    }

    // Truy xuất con trỏ tại vị trí index (trả về nullptr nếu ngoài biên) - O(1)
    void *get(int index) const {
        if (index < 0 || index >= size) {
            return nullptr;
        }
        return data[index];
    }

    // Trả về số lượng phần tử hiện tại - O(1)
    int getSize() const {
        return size;
    }
};
// ============= HASH TABLE (BẢN CŨ KIỂU C) ==============
/**
 * @brief Phần tử (node) trong chuỗi xung đột (Separate Chaining) của bảng băm bản cũ.
 */
typedef struct HashTableItemInfo {
    int id;
	void *data;
	struct HashTableItemInfo *next;
} HashTableItem;

/**
 * @brief Bảng băm bản nguyên mẫu dùng phép băm chia lấy dư (key % m) và cấp phát bằng malloc.
 */
struct HashTableInfo {
	int m;
	HashTableItem **T;
    
    // Khởi tạo bảng băm kích thước m bucket rỗng - O(m)
    HashTableInfo* create_hashtable(int m) {
        HashTableInfo* HT = (HashTableInfo*)malloc(sizeof(struct HashTableInfo));
        if (!HT) return NULL;

        HT->m = m;
        HT->T = (HashTableItem**)malloc(sizeof(HashTableItem*) * m);
        if (!HT->T) {
            free(HT);
            return NULL;
        }

        for (int i = 0; i < m; i++) 
            HT->T[i] = NULL;

        return HT;
    }

    // Hàm băm đơn giản theo phép chia lấy dư - O(1)
    Position Hash(int key, int m) {
        return key%m;
    }

    // Khung hàm chèn bản phác thảo (chưa hoàn thiện — đã thay bằng source/core/HashTable.h)
    void insert(HashTableInfo* HT, HashTableItem* item) {
    }
};
typedef struct HashTableInfo *HashTable;
// ============== QUEUE (ĐÃ CHUYỂN SANG source/core/Queue.h) ==============

// ============== BST (ĐÃ NÂNG CẤP THÀNH source/core/AVL.h) ==============

// ============== HEAP (ĐÃ CHUYỂN SANG source/core/BinaryHeap.h) ==============

// Điểm chạy thử cục bộ khi biên dịch độc lập với cờ -DRUN_TEST_CTDL
#ifdef RUN_TEST_CTDL
int main() {
    ios_base::sync_with_stdio(false);
    cin.tie(nullptr);

    return 0;
}
#endif