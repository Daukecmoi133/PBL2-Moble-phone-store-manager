/**
 * @file OrderRepository.h
 * @brief Tầng truy xuất dữ liệu đơn hàng (Order).
 *
 * - Tệp dữ liệu quản lý: `data/PAY/Order/Orders.txt` (12 cột theo `SchemaHelper::ORDERS_HEADER`).
 * - Cấu trúc lưu trên RAM: `Vector<Order>` (lưu trực tiếp theo giá trị).
 * - Cơ chế toàn vẹn dữ liệu: Ghi nguyên tử (Atomic Write qua `FileHelper::atomicWrite`) và
 *   rollback snapshot RAM khi ghi đĩa thất bại; lọc UTF-8 BOM và kiểm tra tương thích ngược
 *   schema header V1/V2 qua `SchemaHelper::inspectFirstLine`.
 */
#ifndef ORDERREPOSITORY_H
#define ORDERREPOSITORY_H

#include <iostream>
#include <fstream>
#include <string>
#include "../models/Order.h"
#include "../core/Vector.h"
#include "../utils/StringHelper.h"
#include "../utils/PathHelper.h"
#include "../utils/FileHelper.h"
#include "../utils/SchemaHelper.h"

/**
 * @class OrderRepository
 * @brief Quản lý nạp, lưu và CRUD danh sách đơn hàng từ tệp `Orders.txt`.
 *
 * Các thao tác tìm theo ID, khách hàng, trạng thái có độ phức tạp O(N);
 * kiểm tra sản phẩm trong đơn hàng (`containsPhone`) có độ phức tạp O(N * M).
 */
class OrderRepository {
private:
    std::string filePath;   // Đường dẫn đã chuẩn hóa tới Orders.txt
    Vector<Order> orders;   // Danh sách đơn hàng lưu trên RAM

    // Tạo tệp Orders.txt mới kèm header chuẩn 12 cột khi tệp chưa tồn tại
    bool createEmptyFile() const;

public:
    // Khởi tạo Repository và chuẩn hóa đường dẫn tệp qua PathHelper
    OrderRepository(std::string path = "data/PAY/Order/Orders.txt");

    // Nạp toàn bộ đơn hàng từ tệp vào RAM (O(N)); xử lý UTF-8 BOM, CRLF và kiểm tra schema V1/V2
    bool loadFromFile();

    // Ghi toàn bộ danh sách RAM xuống tệp qua cơ chế Atomic Write (O(N))
    bool saveToFile() const;
    const std::string& getFilePath() const { return filePath; }

    // Truy xuất toàn bộ danh sách đơn hàng trên RAM (O(1))
    const Vector<Order>& getAllOrders() const;
    Vector<Order>& getAllOrders();

    // Tìm đơn hàng theo ID (O(N))
    Order* findById(const std::string& orderId);
    const Order* findById(const std::string& orderId) const;

    // Lọc danh sách đơn hàng theo mã khách hàng (O(N))
    Vector<Order> findByCustomerId(const std::string& customerId) const;

    // Lọc danh sách đơn hàng theo trạng thái xử lý OrderStatus (O(N))
    Vector<Order> findByStatus(OrderStatus status) const;

    // Kiểm tra sản phẩm phoneId có nằm trong chi tiết đơn hàng nào hay không (O(N * M))
    bool containsPhone(const std::string& phoneId) const;

    // CRUD kèm đồng bộ đĩa ngay và rollback snapshot RAM nếu ghi tệp thất bại (O(N))
    bool addOrder(const Order& order);
    bool updateOrder(const Order& updatedOrder);
    bool deleteOrder(const std::string& id);

    // Kiểm tra mã đơn hàng đã tồn tại hay chưa (O(N))
    bool existsById(const std::string& id) const;
};

// ================= CÀI ĐẶT CHI TIẾT =================

// Tạo tệp Orders.txt mới với dòng tiêu đề chuẩn 12 cột (bao gồm discountCode)
inline bool OrderRepository::createEmptyFile() const {
    return FileHelper::createEmptyFileWithHeader(
        filePath,
        SchemaHelper::ORDERS_HEADER
    );
}

inline OrderRepository::OrderRepository(std::string path)
    : filePath(PathHelper::resolveDataPath(path)) {}

// Nạp dữ liệu từ Orders.txt vào RAM (O(N)):
// - Tự tạo tệp rỗng kèm header nếu chưa tồn tại.
// - Lọc UTF-8 BOM, nhận diện header chuẩn/legacy V1/V2 qua SchemaHelper, bỏ qua dòng lỗi định dạng.
inline bool OrderRepository::loadFromFile() {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        std::cerr << "[Canh bao] Khong the mo file: " << filePath
                  << ". Dang tao file moi..." << std::endl;
        return createEmptyFile();
    }

    orders.clear();
    std::string line;
    bool isFirstNonEmpty = true;
    int lineNum = 0;

    while (std::getline(file, line)) {
        ++lineNum;
        if (lineNum == 1) StringHelper::stripUtf8Bom(line);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (StringHelper::trim(line).empty()) continue;

        if (isFirstNonEmpty) {
            isFirstNonEmpty = false;
            auto kind = SchemaHelper::inspectFirstLine(
                line,
                SchemaHelper::ORDERS_HEADER,
                {SchemaHelper::ORDERS_V2_HEADER, SchemaHelper::ORDERS_V1_HEADER},
                filePath,
                [](const std::string& l) {
                    return SchemaHelper::looksLikePrefixedRecord(l, "ORD");
                });
            if (kind != SchemaHelper::FirstLineKind::DATA_ROW) {
                continue;
            }
        }

        try {
            Order o = Order::fromFileLine(line);
            if (!o.getID().empty()) {
                orders.push_back(o);
            }
        } catch (const std::exception& e) {
            std::cerr << "[Canh bao] Loi doc dong " << lineNum
                      << " trong " << filePath << ": " << e.what() << std::endl;
        } catch (...) {
            std::cerr << "[Canh bao] Loi khong xac dinh tai dong " << lineNum
                      << " trong " << filePath << std::endl;
        }
    }
    file.close();
    return true;
}

// Ghi toàn bộ danh sách đơn hàng xuống tệp qua Atomic Write (O(N))
inline bool OrderRepository::saveToFile() const {
    return FileHelper::atomicWrite(filePath, [&](std::ofstream& file) {
        file << SchemaHelper::ORDERS_HEADER << "\n";
        for (int i = 0; i < orders.getSize(); ++i) {
            file << orders[i].toFileString() << "\n";
        }
        return file.good();
    });
}

inline const Vector<Order>& OrderRepository::getAllOrders() const { return orders; }
inline Vector<Order>& OrderRepository::getAllOrders() { return orders; }

// Tìm Order theo ID (duyệt tuyến tính O(N))
inline Order* OrderRepository::findById(const std::string& orderId) {
    for (int i = 0; i < orders.getSize(); ++i) {
        if (orders[i].getID() == orderId) return &orders[i];
    }
    return nullptr;
}

inline const Order* OrderRepository::findById(const std::string& orderId) const {
    for (int i = 0; i < orders.getSize(); ++i) {
        if (orders[i].getID() == orderId) return &orders[i];
    }
    return nullptr;
}

// Lọc tất cả đơn hàng của một khách hàng (O(N))
inline Vector<Order> OrderRepository::findByCustomerId(const std::string& customerId) const {
    Vector<Order> result;
    for (int i = 0; i < orders.getSize(); ++i) {
        if (orders[i].getCustomerId() == customerId) {
            result.push_back(orders[i]);
        }
    }
    return result;
}

// Lọc đơn hàng theo trạng thái xử lý (O(N))
inline Vector<Order> OrderRepository::findByStatus(OrderStatus status) const {
    Vector<Order> result;
    for (int i = 0; i < orders.getSize(); ++i) {
        if (orders[i].getStatus() == status) {
            result.push_back(orders[i]);
        }
    }
    return result;
}

// Kiểm tra xem một sản phẩm có trong bất kỳ đơn hàng nào không (O(N * M))
inline bool OrderRepository::containsPhone(const std::string& phoneId) const {
    for (int i = 0; i < orders.getSize(); ++i) {
        const Vector<OrderDetail>& details = orders[i].getDetails();
        for (int j = 0; j < details.getSize(); ++j) {
            if (details[j].getPhoneId() == phoneId) return true;
        }
    }
    return false;
}

// Thêm đơn hàng mới (rollback snapshot RAM nếu ghi tệp thất bại)
inline bool OrderRepository::addOrder(const Order& order) {
    if (existsById(order.getID())) {
        std::cerr << "[Canh bao] ID don hang da ton tai: " << order.getID() << std::endl;
        return false;
    }
    // Lưu snapshot RAM để khôi phục nếu thao tác ghi tệp thất bại
    Vector<Order> backup = orders;
    orders.push_back(order);
    if (!saveToFile()) {
        orders = backup; // Khôi phục snapshot RAM
        return false;
    }
    return true;
}

// Cập nhật đơn hàng theo ID (rollback snapshot RAM nếu ghi tệp thất bại)
inline bool OrderRepository::updateOrder(const Order& updatedOrder) {
    for (int i = 0; i < orders.getSize(); ++i) {
        if (orders[i].getID() == updatedOrder.getID()) {
            // Lưu snapshot RAM để khôi phục nếu thao tác ghi tệp thất bại
            Vector<Order> backup = orders;
            orders[i] = updatedOrder;
            if (!saveToFile()) {
                orders = backup; // Khôi phục snapshot RAM
                return false;
            }
            return true;
        }
    }
    std::cerr << "[Canh bao] Khong tim thay don hang ID: " << updatedOrder.getID() << std::endl;
    return false;
}

// Xóa đơn hàng theo ID (rollback snapshot RAM nếu ghi tệp thất bại)
inline bool OrderRepository::deleteOrder(const std::string& id) {
    for (int i = 0; i < orders.getSize(); ++i) {
        if (orders[i].getID() == id) {
            // Lưu snapshot RAM để khôi phục nếu thao tác ghi tệp thất bại
            Vector<Order> backup = orders;
            orders.removeAt(i);
            if (!saveToFile()) {
                orders = backup; // Khôi phục snapshot RAM
                return false;
            }
            return true;
        }
    }
    std::cerr << "[Canh bao] Khong tim thay don hang ID de xoa: " << id << std::endl;
    return false;
}

inline bool OrderRepository::existsById(const std::string& id) const {
    return findById(id) != nullptr;
}

#endif // ORDERREPOSITORY_H
