/**
 * @file InvoiceRepository.h
 * @brief Tầng truy xuất dữ liệu hóa đơn thanh toán (Invoice).
 *
 * - Tệp dữ liệu quản lý: `data/PAY/Invoices.txt` (9 cột theo `SchemaHelper::INVOICES_HEADER`).
 * - Cấu trúc lưu trên RAM: `Vector<Invoice>` (lưu trực tiếp theo giá trị).
 * - Cơ chế toàn vẹn dữ liệu: Ghi nguyên tử (Atomic Write qua `FileHelper::atomicWrite`) và
 *   rollback snapshot RAM khi ghi đĩa thất bại; lọc UTF-8 BOM và kiểm tra tương thích ngược
 *   schema header V1/V2 qua `SchemaHelper::inspectFirstLine`.
 */
#ifndef INVOICEREPOSITORY_H
#define INVOICEREPOSITORY_H

#include <iostream>
#include <fstream>
#include <string>
#include "../models/Invoice.h"
#include "../core/Vector.h"
#include "../utils/StringHelper.h"
#include "../utils/PathHelper.h"
#include "../utils/FileHelper.h"
#include "../utils/SchemaHelper.h"

/**
 * @class InvoiceRepository
 * @brief Quản lý nạp, lưu và CRUD danh sách hóa đơn từ tệp `Invoices.txt`.
 *
 * Các thao tác tìm kiếm theo mã hóa đơn, mã đơn hàng, khách hàng, nhân viên có độ phức tạp O(N);
 * kiểm tra sản phẩm trong hóa đơn (`containsPhone`) có độ phức tạp O(N * M) với M là số dòng chi tiết.
 */
class InvoiceRepository {
private:
    std::string filePath;       // Đường dẫn đã chuẩn hóa tới Invoices.txt
    Vector<Invoice> invoices;   // Danh sách hóa đơn lưu trên RAM

    // Tạo tệp Invoices.txt mới kèm header chuẩn 9 cột khi tệp chưa tồn tại
    bool createEmptyFile() const;

public:
    // Khởi tạo Repository và chuẩn hóa đường dẫn tệp qua PathHelper
    InvoiceRepository(std::string path = "data/PAY/Invoices.txt");

    // Nạp toàn bộ hóa đơn từ tệp vào RAM (O(N)); xử lý UTF-8 BOM, CRLF và kiểm tra schema V1/V2
    bool loadFromFile();

    // Ghi toàn bộ danh sách RAM xuống tệp qua cơ chế Atomic Write (O(N))
    bool saveToFile() const;
    const std::string& getFilePath() const { return filePath; }

    // Truy xuất toàn bộ danh sách hóa đơn trên RAM (O(1))
    const Vector<Invoice>& getAll() const;
    Vector<Invoice>& getAll();

    // Tìm hóa đơn theo ID (O(N))
    Invoice* findById(const std::string& invoiceId);
    const Invoice* findById(const std::string& invoiceId) const;

    // Tìm hóa đơn theo mã đơn hàng liên kết orderId (O(N))
    Invoice* findByOrderId(const std::string& orderId);
    const Invoice* findByOrderId(const std::string& orderId) const;

    // Lọc tất cả hóa đơn thuộc một khách hàng (O(N))
    Vector<Invoice> findByCustomerId(const std::string& customerId) const;

    // Lọc tất cả hóa đơn do một nhân viên lập (O(N))
    Vector<Invoice> findByEmployeeId(const std::string& employeeId) const;

    // Kiểm tra sản phẩm phoneId có xuất hiện trong chi tiết hóa đơn nào hay không (O(N * M))
    bool containsPhone(const std::string& phoneId) const;

    // CRUD kèm đồng bộ đĩa ngay và rollback snapshot RAM nếu ghi tệp thất bại (O(N))
    bool addInvoice(const Invoice& invoice);
    bool updateInvoice(const Invoice& updatedInvoice);
    bool deleteInvoice(const std::string& id);

    // Kiểm tra mã hóa đơn đã tồn tại hay chưa (O(N))
    bool existsById(const std::string& id) const;
};

// ================= CÀI ĐẶT CHI TIẾT =================

// Tạo tệp Invoices.txt mới với dòng tiêu đề chuẩn 9 cột (bao gồm discountCode)
inline bool InvoiceRepository::createEmptyFile() const {
    return FileHelper::createEmptyFileWithHeader(
        filePath,
        SchemaHelper::INVOICES_HEADER
    );
}

inline InvoiceRepository::InvoiceRepository(std::string path)
    : filePath(PathHelper::resolveDataPath(path)) {}

// Nạp dữ liệu từ Invoices.txt vào RAM (O(N)):
// - Tự tạo tệp rỗng kèm header nếu chưa tồn tại.
// - Lọc UTF-8 BOM, nhận diện header chuẩn/legacy V1/V2 qua SchemaHelper, bỏ qua dòng lỗi định dạng.
inline bool InvoiceRepository::loadFromFile() {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        std::cerr << "[Canh bao] Khong the mo file: " << filePath
                  << ". Dang tao file moi..." << std::endl;
        return createEmptyFile();
    }

    invoices.clear();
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
                SchemaHelper::INVOICES_HEADER,
                {SchemaHelper::INVOICES_V2_HEADER, SchemaHelper::INVOICES_V1_HEADER},
                filePath,
                [](const std::string& l) {
                    return SchemaHelper::looksLikePrefixedRecord(l, "INV");
                });
            if (kind != SchemaHelper::FirstLineKind::DATA_ROW) {
                continue;
            }
        }

        try {
            Invoice inv = Invoice::fromFileLine(line);
            if (!inv.getID().empty()) {
                invoices.push_back(inv);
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

// Ghi toàn bộ danh sách hóa đơn xuống tệp qua Atomic Write (O(N))
inline bool InvoiceRepository::saveToFile() const {
    return FileHelper::atomicWrite(filePath, [&](std::ofstream& file) {
        file << SchemaHelper::INVOICES_HEADER << "\n";
        for (int i = 0; i < invoices.getSize(); ++i) {
            file << invoices[i].toFileString() << "\n";
        }
        return file.good();
    });
}

inline const Vector<Invoice>& InvoiceRepository::getAll() const { return invoices; }
inline Vector<Invoice>& InvoiceRepository::getAll() { return invoices; }

// Tìm Invoice theo ID (duyệt tuyến tính O(N))
inline Invoice* InvoiceRepository::findById(const std::string& invoiceId) {
    for (int i = 0; i < invoices.getSize(); ++i) {
        if (invoices[i].getID() == invoiceId) return &invoices[i];
    }
    return nullptr;
}

inline const Invoice* InvoiceRepository::findById(const std::string& invoiceId) const {
    for (int i = 0; i < invoices.getSize(); ++i) {
        if (invoices[i].getID() == invoiceId) return &invoices[i];
    }
    return nullptr;
}

// Tìm Invoice theo orderId (duyệt tuyến tính O(N))
inline Invoice* InvoiceRepository::findByOrderId(const std::string& orderId) {
    for (int i = 0; i < invoices.getSize(); ++i) {
        if (invoices[i].getOrderId() == orderId) return &invoices[i];
    }
    return nullptr;
}

inline const Invoice* InvoiceRepository::findByOrderId(const std::string& orderId) const {
    for (int i = 0; i < invoices.getSize(); ++i) {
        if (invoices[i].getOrderId() == orderId) return &invoices[i];
    }
    return nullptr;
}

// Lọc tất cả hóa đơn của một khách hàng (O(N))
inline Vector<Invoice> InvoiceRepository::findByCustomerId(const std::string& customerId) const {
    Vector<Invoice> result;
    for (int i = 0; i < invoices.getSize(); ++i) {
        if (invoices[i].getCustomerId() == customerId) {
            result.push_back(invoices[i]);
        }
    }
    return result;
}

// Lọc tất cả hóa đơn do một nhân viên lập (O(N))
inline Vector<Invoice> InvoiceRepository::findByEmployeeId(const std::string& employeeId) const {
    Vector<Invoice> result;
    for (int i = 0; i < invoices.getSize(); ++i) {
        if (invoices[i].getEmployeeId() == employeeId) {
            result.push_back(invoices[i]);
        }
    }
    return result;
}

// Kiểm tra xem có hóa đơn nào chứa sản phẩm với ID tương ứng không (O(N * M))
inline bool InvoiceRepository::containsPhone(const std::string& phoneId) const {
    for (int i = 0; i < invoices.getSize(); ++i) {
        const Vector<OrderDetail>& details = invoices[i].getDetails();
        for (int j = 0; j < details.getSize(); ++j) {
            if (details[j].getPhoneId() == phoneId) return true;
        }
    }
    return false;
}

// Thêm hóa đơn mới (rollback snapshot RAM nếu ghi tệp thất bại)
inline bool InvoiceRepository::addInvoice(const Invoice& invoice) {
    if (existsById(invoice.getID())) {
        std::cerr << "[Canh bao] ID hoa don da ton tai: " << invoice.getID() << std::endl;
        return false;
    }
    Vector<Invoice> backup = invoices;
    invoices.push_back(invoice);
    if (!saveToFile()) {
        invoices = backup; // Khôi phục snapshot RAM khi ghi tệp thất bại
        return false;
    }
    return true;
}

// Cập nhật hóa đơn theo ID (rollback snapshot RAM nếu ghi tệp thất bại)
inline bool InvoiceRepository::updateInvoice(const Invoice& updatedInvoice) {
    for (int i = 0; i < invoices.getSize(); ++i) {
        if (invoices[i].getID() == updatedInvoice.getID()) {
            Vector<Invoice> backup = invoices;
            invoices[i] = updatedInvoice;
            if (!saveToFile()) {
                invoices = backup; // Khôi phục snapshot RAM khi ghi tệp thất bại
                return false;
            }
            return true;
        }
    }
    std::cerr << "[Canh bao] Khong tim thay hoa don ID: " << updatedInvoice.getID() << std::endl;
    return false;
}

// Xóa hóa đơn theo ID (rollback snapshot RAM nếu ghi tệp thất bại)
inline bool InvoiceRepository::deleteInvoice(const std::string& id) {
    for (int i = 0; i < invoices.getSize(); ++i) {
        if (invoices[i].getID() == id) {
            Vector<Invoice> backup = invoices;
            invoices.removeAt(i);
            if (!saveToFile()) {
                invoices = backup; // Khôi phục snapshot RAM khi ghi tệp thất bại
                return false;
            }
            return true;
        }
    }
    std::cerr << "[Canh bao] Khong tim thay hoa don ID de xoa: " << id << std::endl;
    return false;
}

inline bool InvoiceRepository::existsById(const std::string& id) const {
    return findById(id) != nullptr;
}

#endif // INVOICEREPOSITORY_H