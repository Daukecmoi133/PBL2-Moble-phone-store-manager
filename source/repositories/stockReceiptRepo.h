/**
 * @file stockReceiptRepo.h
 * @brief Tệp Repository phiếu nhập kho phiên bản cũ (LEGACY - KHÔNG SỬ DỤNG TRONG LUỒNG CHÍNH).
 *
 * - Trạng thái sử dụng: TỆP LEGACY đã được thay thế hoàn toàn bởi `StockReceiptRepository.h`
 *   (chuẩn hóa đặt tên PascalCase và dùng chung include guard `STOCKRECEIPTREPOSITORY_H`).
 *   Hiện không được `#include` ở bất kỳ mô-đun nào trong chương trình.
 * - Tệp dữ liệu mục tiêu: `data/Device/StockReceipts.txt`.
 * - Cấu trúc lưu trên RAM: `Vector<ImportReceipt>`.
 * - Hạn chế của bản legacy (đã khắc phục ở `StockReceiptRepository.h`): Không chuẩn hóa đường dẫn
 *   bằng `PathHelper`, không lọc UTF-8 BOM hay kiểm tra header qua `SchemaHelper`, ghi trực tiếp
 *   bằng `std::ofstream` (chưa dùng Atomic Write) và không có rollback snapshot RAM khi ghi lỗi.
 */
#ifndef STOCKRECEIPTREPOSITORY_H
#define STOCKRECEIPTREPOSITORY_H

#include <iostream>
#include <fstream>
#include <string>
#include "../models/ImportReceipt.h"
#include "../core/Vector.h"
#include "../utils/StringHelper.h"

/**
 * @class StockReceiptRepository
 * @brief Bản cài đặt legacy cho kho lưu trữ phiếu nhập kho (`ImportReceipt`).
 *
 * Tra cứu theo ID có độ phức tạp O(N); `containsPhone` có độ phức tạp O(N * M).
 */
class StockReceiptRepository {
private:
    std::string filePath;           // Đường dẫn thô tới StockReceipts.txt (chưa qua PathHelper)
    Vector<ImportReceipt> receipts; // Danh sách phiếu nhập kho trên RAM

public:
    // Khởi tạo Repository bản legacy với đường dẫn tệp mặc định
    StockReceiptRepository(std::string path = "data/Device/StockReceipts.txt");

    // Nạp danh sách phiếu nhập kho từ tệp vào RAM bằng cách tách thủ công '|' và ';' (O(N * M))
    bool loadFromFile();

    // Ghi đè trực tiếp toàn bộ danh sách xuống tệp bằng std::ofstream (không Atomic Write, O(N))
    bool saveToFile() const;

    // Truy xuất toàn bộ danh sách phiếu nhập kho trên RAM (O(1))
    const Vector<ImportReceipt>& getAll() const;
    Vector<ImportReceipt>& getAll();

    // Tìm phiếu nhập kho theo ID bằng duyệt tuyến tính O(N)
    ImportReceipt* findById(const std::string& receiptId);
    const ImportReceipt* findById(const std::string& receiptId) const;

    // CRUD bản legacy: cập nhật RAM rồi gọi saveToFile() (không kiểm tra trùng ID, không rollback RAM)
    bool addReceipt(const ImportReceipt& receipt);
    bool updateReceipt(const ImportReceipt& updatedReceipt);
    bool deleteReceipt(const std::string& id);

    // Kiểm tra sản phẩm id có xuất hiện trong chi tiết phiếu nhập nào hay không (O(N * M))
    bool containsPhone(const std::string& id) const;
};

// ================= CÀI ĐẶT CHI TIẾT (LEGACY) =================

inline StockReceiptRepository::StockReceiptRepository(std::string path) : filePath(path) {}

// Đọc tệp StockReceipts.txt theo định dạng cũ (bỏ qua dòng đầu làm header, tách trường bằng StringHelper::split)
inline bool StockReceiptRepository::loadFromFile() {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        return false;
    }

    receipts.clear();
    std::string line;
    bool isHeader = true;

    while (std::getline(file, line)) {
        line = StringHelper::trim(line);
        if (line.empty() || line == "...") continue;

        if (isHeader) {
            isHeader = false;
            continue;
        }

        Vector<std::string> parts = StringHelper::split(line, '|');
        if (parts.getSize() >= 4) {
            std::string id = StringHelper::trim(parts[0]);
            std::string supplierId = StringHelper::trim(parts[1]);
            std::string employeeId = StringHelper::trim(parts[2]);
            DateTime importTime = DateTime::fromString(StringHelper::trim(parts[3]));

            ImportReceipt receipt(id, supplierId, employeeId);
            receipt.setImportTime(importTime);

            if (parts.getSize() >= 5) {
                std::string detailsStr = StringHelper::trim(parts[4]);
                Vector<std::string> itemTokens = StringHelper::split(detailsStr, ';');
                for (int i = 0; i < itemTokens.getSize(); ++i) {
                    Vector<std::string> d = StringHelper::split(itemTokens[i], ',');
                    if (d.getSize() >= 4) {
                        std::string pId = StringHelper::trim(d[0]);
                        std::string pName = StringHelper::trim(d[1]);
                        int qty = 1;
                        double price = 0.0;
                        try {
                            qty = std::stoi(StringHelper::trim(d[2]));
                            price = StringHelper::parsePrice(d[3]);
                        } catch (...) {}
                        receipt.addDetail(OrderDetail(pId, pName, qty, price));
                    }
                }
            }
            receipts.push_back(receipt);
        }
    }
    file.close();
    return true;
}

// Ghi đè trực tiếp xuống tệp (không Atomic Write)
inline bool StockReceiptRepository::saveToFile() const {
    std::ofstream file(filePath);
    if (!file.is_open()) {
        return false;
    }

    file << "id|supplierId|employeeId|importTime|details\n";
    for (int i = 0; i < receipts.getSize(); ++i) {
        file << receipts[i].toFileString() << "\n";
    }
    file.close();
    return true;
}

inline const Vector<ImportReceipt>& StockReceiptRepository::getAll() const {
    return receipts;
}

inline Vector<ImportReceipt>& StockReceiptRepository::getAll() {
    return receipts;
}

// Tìm phiếu nhập theo ID (O(N))
inline ImportReceipt* StockReceiptRepository::findById(const std::string& receiptId) {
    for (int i = 0; i < receipts.getSize(); ++i) {
        if (receipts[i].getID() == receiptId) {
            return &receipts[i];
        }
    }
    return nullptr;
}

inline const ImportReceipt* StockReceiptRepository::findById(const std::string& receiptId) const {
    for (int i = 0; i < receipts.getSize(); ++i) {
        if (receipts[i].getID() == receiptId) {
            return &receipts[i];
        }
    }
    return nullptr;
}

// Thêm phiếu nhập và ghi tệp (không kiểm tra trùng ID, không rollback RAM nếu ghi lỗi)
inline bool StockReceiptRepository::addReceipt(const ImportReceipt& receipt) {
    receipts.push_back(receipt);
    return saveToFile();
}

// Cập nhật phiếu nhập theo ID (O(N), không rollback RAM nếu ghi lỗi)
inline bool StockReceiptRepository::updateReceipt(const ImportReceipt& updatedReceipt) {
    for (int i = 0; i < receipts.getSize(); ++i) {
        if (receipts[i].getID() == updatedReceipt.getID()) {
            receipts[i] = updatedReceipt;
            return saveToFile();
        }
    }
    return false;
}

// Xóa phiếu nhập theo ID (O(N), không rollback RAM nếu ghi lỗi)
inline bool StockReceiptRepository::deleteReceipt(const std::string& id) {
    for (int i = 0; i < receipts.getSize(); ++i) {
        if (receipts[i].getID() == id) {
            receipts.removeAt(i);
            return saveToFile();
        }
    }
    return false;
}

// Kiểm tra sản phẩm có nằm trong bất kỳ phiếu nhập nào hay không (O(N * M))
inline bool StockReceiptRepository::containsPhone(const std::string& id) const {
    for (int i = 0; i < receipts.getSize(); ++i) {
        const Vector<OrderDetail>& details = receipts[i].getDetails();
        for (int j = 0; j < details.getSize(); ++j) {
            if (details[j].getPhoneId() == id) {
                return true;
            }
        }
    }
    return false;
}

#endif // STOCKRECEIPTREPOSITORY_H