/**
 * @file CustomerRepository.h
 * @brief Tầng truy xuất dữ liệu khách hàng (Customer).
 *
 * - Tệp dữ liệu quản lý: `data/people/Customers.txt` (12 cột theo `SchemaHelper::CUSTOMERS_HEADER`).
 * - Cấu trúc lưu trên RAM: `Vector<Customer>` (mảng động tự cài đặt, lưu trực tiếp theo giá trị).
 * - Cơ chế toàn vẹn dữ liệu: Ghi nguyên tử (Atomic Write qua `FileHelper::atomicWrite`) và
 *   sao lưu snapshot RAM để rollback khi ghi tệp thất bại; hỗ trợ lọc UTF-8 BOM và kiểm tra
 *   tương thích ngược schema header V1 qua `SchemaHelper::inspectFirstLine`.
 */
#ifndef CUSTOMERREPOSITORY_H
#define CUSTOMERREPOSITORY_H

#include <iostream>
#include <fstream>
#include <string>
#include "../models/Customer.h"
#include "../core/Vector.h"
#include "../utils/StringHelper.h"
#include "../utils/PathHelper.h"
#include "../utils/FileHelper.h"
#include "../utils/SchemaHelper.h"

/**
 * @class CustomerRepository
 * @brief Quản lý nạp, lưu và CRUD danh sách khách hàng trên tệp `Customers.txt`.
 *
 * Tầng Repository chỉ xử lý lưu trữ và truy vấn cơ bản, tách biệt khỏi nghiệp vụ tầng Service.
 * Các phép tìm kiếm theo ID, username, số điện thoại và họ tên có độ phức tạp tuyến tính O(N).
 */
class CustomerRepository {
private:
    std::string filePath;       // Đường dẫn tuyệt đối đã chuẩn hóa tới Customers.txt
    Vector<Customer> customers; // Danh sách khách hàng lưu trên RAM
    bool loadAttempted = false; // Cờ đánh dấu đã gọi loadFromFile() hay chưa
    bool loadSucceeded = false; // Cờ đánh dấu lần nạp gần nhất thành công hay thất bại

    // Tạo tệp Customers.txt mới kèm header chuẩn 12 cột khi tệp chưa tồn tại
    bool createEmptyFile() const;

public:
    // Khởi tạo Repository và chuẩn hóa đường dẫn tệp qua PathHelper
    CustomerRepository(std::string path = "data/people/Customers.txt");

    // Nạp toàn bộ khách hàng từ tệp vào RAM (O(N)); xử lý UTF-8 BOM, CRLF và kiểm tra schema V1
    bool loadFromFile();

    // Ghi toàn bộ danh sách RAM xuống tệp qua cơ chế Atomic Write (O(N))
    bool saveToFile() const;
    const std::string& getFilePath() const { return filePath; }

    // Trả về true nếu đã gọi loadFromFile() nhưng không đọc/tạo được tệp dữ liệu
    // (dùng để tầng xác thực báo lỗi lưu trữ thay vì hiểu nhầm là tài khoản không tồn tại)
    bool hasLoadError() const { return loadAttempted && !loadSucceeded; }

    // Truy xuất toàn bộ danh sách khách hàng trên RAM (O(1))
    const Vector<Customer>& getAll() const;
    Vector<Customer>& getAll();

    // Tìm khách hàng theo mã ID; trả về con trỏ vào phần tử trên RAM hoặc nullptr (O(N))
    Customer* findById(const std::string& id);
    const Customer* findById(const std::string& id) const;

    // Tìm khách hàng theo tên đăng nhập username (O(N))
    Customer* findByUsername(const std::string& username);
    const Customer* findByUsername(const std::string& username) const;

    // Tìm khách hàng theo số điện thoại định danh (O(N))
    Customer* findByPhone(const std::string& phone);
    const Customer* findByPhone(const std::string& phone) const;

    // Tìm kiếm khách hàng theo họ tên chứa từ khóa, không phân biệt hoa thường (O(N))
    Vector<Customer> searchByName(const std::string& keyword) const;

    // CRUD kèm đồng bộ đĩa ngay và rollback snapshot RAM nếu saveToFile() thất bại (O(N))
    bool addCustomer(const Customer& cust);
    bool updateCustomer(const Customer& updatedCust);
    bool deleteCustomer(const std::string& id);

    // Kiểm tra sự tồn tại theo ID / username / số điện thoại (O(N))
    bool existsById(const std::string& id) const;
    bool existsByUsername(const std::string& username) const;
    bool existsByPhone(const std::string& phone) const;
};

// ================= CÀI ĐẶT CHI TIẾT =================

// Tạo tệp Customers.txt mới với dòng tiêu đề chuẩn 12 cột
inline bool CustomerRepository::createEmptyFile() const {
    return FileHelper::createEmptyFileWithHeader(
        filePath,
        SchemaHelper::CUSTOMERS_HEADER
    );
}

inline CustomerRepository::CustomerRepository(std::string path)
    : filePath(PathHelper::resolveDataPath(path)) {}

// Nạp dữ liệu từ Customers.txt vào RAM (O(N)):
// - Tự tạo tệp rỗng kèm header nếu chưa tồn tại.
// - Lọc UTF-8 BOM ở dòng đầu, kiểm tra header chuẩn/legacy V1 qua SchemaHelper.
// - Cảnh báo an ninh nếu phát hiện mật khẩu chưa băm; bỏ qua dòng lỗi để đọc tiếp.
inline bool CustomerRepository::loadFromFile() {
    loadAttempted = true;
    loadSucceeded = false;
    std::ifstream file(filePath);
    if (!file.is_open()) {
        std::cerr << "[Canh bao] Khong the mo file: " << filePath
                  << ". Dang tao file moi..." << std::endl;
        loadSucceeded = createEmptyFile();
        return loadSucceeded;
    }

    customers.clear();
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
                SchemaHelper::CUSTOMERS_HEADER,
                {SchemaHelper::CUSTOMERS_V1_HEADER, SchemaHelper::CUSTOMERS_V1_HEADER_LOWER},
                filePath,
                [](const std::string& l) {
                    return SchemaHelper::looksLikePrefixedRecord(l, "CUS");
                });
            if (kind != SchemaHelper::FirstLineKind::DATA_ROW) {
                continue;
            }
        }

        try {
            Customer c = Customer::fromFileLine(line);
            if (!c.getID().empty()) {
                if (!c.getAccount().isPasswordHashed()) {
                    std::cerr << "[CANH BAO AN NINH STARTUP] Khach hang '" << c.getAccount().getUsername()
                              << "' (ID: " << c.getID() << ") trong " << filePath
                              << " dang luu mat khau chua bam! Yeu cau cap nhat mat khau ngay lap tuc.\n";
                }
                customers.push_back(c);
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
    loadSucceeded = true;
    return true;
}

// Ghi toàn bộ danh sách khách hàng xuống tệp qua cơ chế Atomic Write (O(N))
inline bool CustomerRepository::saveToFile() const {
    return FileHelper::atomicWrite(filePath, [&](std::ofstream& file) {
        // Ghi dòng tiêu đề khớp định dạng Customer::toFileString() (12 cột)
        file << SchemaHelper::CUSTOMERS_HEADER << "\n";
        for (int i = 0; i < customers.getSize(); ++i) {
            file << customers[i].toFileString() << "\n";
        }
        return file.good();
    });
}

inline const Vector<Customer>& CustomerRepository::getAll() const { return customers; }
inline Vector<Customer>& CustomerRepository::getAll() { return customers; }

// Tìm Customer theo ID bằng duyệt tuyến tính O(N)
inline Customer* CustomerRepository::findById(const std::string& id) {
    for (int i = 0; i < customers.getSize(); ++i) {
        if (customers[i].getID() == id) return &customers[i];
    }
    return nullptr;
}

inline const Customer* CustomerRepository::findById(const std::string& id) const {
    for (int i = 0; i < customers.getSize(); ++i) {
        if (customers[i].getID() == id) return &customers[i];
    }
    return nullptr;
}

// Tìm Customer theo username bằng duyệt tuyến tính O(N)
inline Customer* CustomerRepository::findByUsername(const std::string& username) {
    for (int i = 0; i < customers.getSize(); ++i) {
        if (customers[i].getAccount().getUsername() == username) return &customers[i];
    }
    return nullptr;
}

inline const Customer* CustomerRepository::findByUsername(const std::string& username) const {
    for (int i = 0; i < customers.getSize(); ++i) {
        if (customers[i].getAccount().getUsername() == username) return &customers[i];
    }
    return nullptr;
}

// Tìm Customer theo số điện thoại bằng duyệt tuyến tính O(N)
inline Customer* CustomerRepository::findByPhone(const std::string& phone) {
    for (int i = 0; i < customers.getSize(); ++i) {
        if (customers[i].getPhoneNumber() == phone) return &customers[i];
    }
    return nullptr;
}

inline const Customer* CustomerRepository::findByPhone(const std::string& phone) const {
    for (int i = 0; i < customers.getSize(); ++i) {
        if (customers[i].getPhoneNumber() == phone) return &customers[i];
    }
    return nullptr;
}

inline bool CustomerRepository::existsByPhone(const std::string& phone) const {
    return findByPhone(phone) != nullptr;
}

// Tìm kiếm theo họ tên khách hàng, không phân biệt hoa thường (O(N))
inline Vector<Customer> CustomerRepository::searchByName(const std::string& keyword) const {
    Vector<Customer> result;
    for (int i = 0; i < customers.getSize(); ++i) {
        if (StringHelper::containsIgnoreCase(customers[i].getFullName(), keyword)) {
            result.push_back(customers[i]);
        }
    }
    return result;
}

// Thêm khách hàng mới (kiểm tra trùng ID trước, rollback snapshot RAM nếu ghi tệp thất bại)
inline bool CustomerRepository::addCustomer(const Customer& cust) {
    if (existsById(cust.getID())) {
        std::cerr << "[Canh bao] ID khach hang da ton tai: " << cust.getID() << std::endl;
        return false;
    }
    Vector<Customer> backup = customers;
    customers.push_back(cust);
    if (!saveToFile()) {
        customers = backup; // Khôi phục snapshot RAM khi ghi tệp thất bại
        return false;
    }
    return true;
}

// Cập nhật khách hàng theo ID (rollback snapshot RAM nếu ghi tệp thất bại)
inline bool CustomerRepository::updateCustomer(const Customer& updatedCust) {
    for (int i = 0; i < customers.getSize(); ++i) {
        if (customers[i].getID() == updatedCust.getID()) {
            Vector<Customer> backup = customers;
            customers[i] = updatedCust;
            if (!saveToFile()) {
                customers = backup; // Khôi phục snapshot RAM khi ghi tệp thất bại
                return false;
            }
            return true;
        }
    }
    std::cerr << "[Canh bao] Khong tim thay ID de cap nhat: " << updatedCust.getID() << std::endl;
    return false;
}

// Xóa khách hàng theo ID (rollback snapshot RAM nếu ghi tệp thất bại)
inline bool CustomerRepository::deleteCustomer(const std::string& id) {
    for (int i = 0; i < customers.getSize(); ++i) {
        if (customers[i].getID() == id) {
            Vector<Customer> backup = customers;
            customers.removeAt(i);
            if (!saveToFile()) {
                customers = backup; // Khôi phục snapshot RAM khi ghi tệp thất bại
                return false;
            }
            return true;
        }
    }
    std::cerr << "[Canh bao] Khong tim thay ID de xoa: " << id << std::endl;
    return false;
}

inline bool CustomerRepository::existsById(const std::string& id) const {
    return findById(id) != nullptr;
}

inline bool CustomerRepository::existsByUsername(const std::string& username) const {
    return findByUsername(username) != nullptr;
}

#endif // CUSTOMERREPOSITORY_H
