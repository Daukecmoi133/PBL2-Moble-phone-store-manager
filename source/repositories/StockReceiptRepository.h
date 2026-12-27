/**
 * @file StockReceiptRepository.h
 * @brief Tầng truy xuất dữ liệu phiếu nhập kho (ImportReceipt) - phiên bản chuẩn thay thế `stockReceiptRepo.h`.
 *
 * - Tệp dữ liệu quản lý: `data/Device/StockReceipts.txt` (theo `SchemaHelper::STOCK_RECEIPTS_HEADER`).
 * - Cấu trúc lưu trên RAM: `Vector<ImportReceipt>` (lưu trực tiếp theo giá trị).
 * - Cơ chế toàn vẹn dữ liệu: Ghi nguyên tử (Atomic Write qua `FileHelper::atomicWrite`) và
 *   rollback snapshot RAM khi ghi đĩa thất bại; lọc UTF-8 BOM và kiểm tra header qua
 *   `SchemaHelper::inspectFirstLine`.
 */
#ifndef STOCKRECEIPTREPOSITORY_H
#define STOCKRECEIPTREPOSITORY_H

#include <iostream>
#include <fstream>
#include <string>
#include "../models/ImportReceipt.h"
#include "../core/Vector.h"
#include "../utils/StringHelper.h"
#include "../utils/PathHelper.h"
#include "../utils/FileHelper.h"
#include "../utils/SchemaHelper.h"

/**
 * @class StockReceiptRepository
 * @brief Quản lý nạp, lưu và CRUD danh sách phiếu nhập kho từ tệp `StockReceipts.txt`.
 *
 * Các phép tìm kiếm theo ID, nhà cung cấp, nhân viên kho có độ phức tạp O(N);
 * kiểm tra sản phẩm trong chi tiết phiếu nhập (`containsPhone`) có độ phức tạp O(N * M).
 */
class StockReceiptRepository {
private:
    std::string filePath;           // Đường dẫn đã chuẩn hóa tới StockReceipts.txt
    Vector<ImportReceipt> receipts; // Danh sách phiếu nhập kho lưu trên RAM

    // Tạo tệp StockReceipts.txt mới kèm header chuẩn khi tệp chưa tồn tại
    bool createEmptyFile() const;

public:
    // Khởi tạo Repository và chuẩn hóa đường dẫn tệp qua PathHelper
    StockReceiptRepository(std::string path = "data/Device/StockReceipts.txt");

    // Nạp toàn bộ phiếu nhập kho từ tệp vào RAM (O(N)); xử lý UTF-8 BOM, CRLF và kiểm tra header
    bool loadFromFile();

    // Ghi toàn bộ danh sách RAM xuống tệp qua cơ chế Atomic Write (O(N))
    bool saveToFile() const;
    const std::string& getFilePath() const { return filePath; }

    // Truy xuất toàn bộ danh sách phiếu nhập kho trên RAM (O(1))
    const Vector<ImportReceipt>& getAll() const;
    Vector<ImportReceipt>& getAll();

    // Tìm phiếu nhập kho theo ID (O(N))
    ImportReceipt* findById(const std::string& receiptId);
    const ImportReceipt* findById(const std::string& receiptId) const;

    // Lọc tất cả phiếu nhập của một nhà cung cấp (O(N))
    Vector<ImportReceipt> findBySupplierId(const std::string& supplierId) const;

    // Lọc tất cả phiếu nhập do một nhân viên kho lập (O(N))
    Vector<ImportReceipt> findByEmployeeId(const std::string& employeeId) const;

    // Kiểm tra sản phẩm phoneId có xuất hiện trong chi tiết phiếu nhập nào hay không (O(N * M))
    bool containsPhone(const std::string& phoneId) const;

    // CRUD kèm đồng bộ đĩa ngay và rollback snapshot RAM nếu ghi tệp thất bại (O(N))
    bool addReceipt(const ImportReceipt& receipt);
    bool updateReceipt(const ImportReceipt& updatedReceipt);
    bool deleteReceipt(const std::string& id);

    // Kiểm tra mã phiếu nhập kho đã tồn tại hay chưa (O(N))
    bool existsById(const std::string& id) const;
};

// ================= CÀI ĐẶT CHI TIẾT =================

// Tạo tệp StockReceipts.txt mới với dòng tiêu đề chuẩn
inline bool StockReceiptRepository::createEmptyFile() const {
    return FileHelper::createEmptyFileWithHeader(
        filePath,
        SchemaHelper::STOCK_RECEIPTS_HEADER
    );
}

inline StockReceiptRepository::StockReceiptRepository(std::string path)
    : filePath(PathHelper::resolveDataPath(path)) {}

// Nạp dữ liệu từ StockReceipts.txt vào RAM (O(N)):
// - Tự tạo tệp rỗng kèm header nếu chưa tồn tại.
// - Lọc UTF-8 BOM, nhận diện header qua SchemaHelper, bỏ qua dòng lỗi định dạng.
inline bool StockReceiptRepository::loadFromFile() {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        std::cerr << "[Canh bao] Khong the mo file: " << filePath
                  << ". Dang tao file moi..." << std::endl;
        return createEmptyFile();
    }

    receipts.clear();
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
                SchemaHelper::STOCK_RECEIPTS_HEADER,
                {},
                filePath,
                [](const std::string& l) {
                    return SchemaHelper::looksLikePrefixedRecord(l, "IMP");
                });
            if (kind != SchemaHelper::FirstLineKind::DATA_ROW) {
                continue;
            }
        }

        try {
            ImportReceipt rec = ImportReceipt::fromFileLine(line);
            if (!rec.getID().empty()) {
                receipts.push_back(rec);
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

// Ghi toàn bộ danh sách phiếu nhập kho xuống tệp qua Atomic Write (O(N))
inline bool StockReceiptRepository::saveToFile() const {
    return FileHelper::atomicWrite(filePath, [&](std::ofstream& file) {
        file << SchemaHelper::STOCK_RECEIPTS_HEADER << "\n";
        for (int i = 0; i < receipts.getSize(); ++i) {
            file << receipts[i].toFileString() << "\n";
        }
        return file.good();
    });
}

inline const Vector<ImportReceipt>& StockReceiptRepository::getAll() const { return receipts; }
inline Vector<ImportReceipt>& StockReceiptRepository::getAll() { return receipts; }

// Tìm ImportReceipt theo ID (duyệt tuyến tính O(N))
inline ImportReceipt* StockReceiptRepository::findById(const std::string& receiptId) {
    for (int i = 0; i < receipts.getSize(); ++i) {
        if (receipts[i].getID() == receiptId) return &receipts[i];
    }
    return nullptr;
}

inline const ImportReceipt* StockReceiptRepository::findById(const std::string& receiptId) const {
    for (int i = 0; i < receipts.getSize(); ++i) {
        if (receipts[i].getID() == receiptId) return &receipts[i];
    }
    return nullptr;
}

// Lọc tất cả phiếu nhập của một nhà cung cấp (O(N))
inline Vector<ImportReceipt> StockReceiptRepository::findBySupplierId(const std::string& supplierId) const {
    Vector<ImportReceipt> result;
    for (int i = 0; i < receipts.getSize(); ++i) {
        if (receipts[i].getSupplierId() == supplierId) {
            result.push_back(receipts[i]);
        }
    }
    return result;
}

// Lọc tất cả phiếu nhập do một nhân viên kho lập (O(N))
inline Vector<ImportReceipt> StockReceiptRepository::findByEmployeeId(const std::string& employeeId) const {
    Vector<ImportReceipt> result;
    for (int i = 0; i < receipts.getSize(); ++i) {
        if (receipts[i].getEmployeeId() == employeeId) {
            result.push_back(receipts[i]);
        }
    }
    return result;
}

// Kiểm tra xem có phiếu nào chứa sản phẩm với ID tương ứng không (O(N * M))
inline bool StockReceiptRepository::containsPhone(const std::string& phoneId) const {
    for (int i = 0; i < receipts.getSize(); ++i) {
        const Vector<OrderDetail>& details = receipts[i].getDetails();
        for (int j = 0; j < details.getSize(); ++j) {
            if (details[j].getPhoneId() == phoneId) return true;
        }
    }
    return false;
}

// Thêm phiếu nhập kho mới (rollback snapshot RAM nếu ghi tệp thất bại)
inline bool StockReceiptRepository::addReceipt(const ImportReceipt& receipt) {
    if (existsById(receipt.getID())) {
        std::cerr << "[Canh bao] ID phieu nhap da ton tai: " << receipt.getID() << std::endl;
        return false;
    }
    Vector<ImportReceipt> backup = receipts;
    receipts.push_back(receipt);
    if (!saveToFile()) {
        receipts = backup; // Khôi phục snapshot RAM khi ghi tệp thất bại
        return false;
    }
    return true;
}

// Cập nhật phiếu nhập kho theo ID (rollback snapshot RAM nếu ghi tệp thất bại)
inline bool StockReceiptRepository::updateReceipt(const ImportReceipt& updatedReceipt) {
    for (int i = 0; i < receipts.getSize(); ++i) {
        if (receipts[i].getID() == updatedReceipt.getID()) {
            Vector<ImportReceipt> backup = receipts;
            receipts[i] = updatedReceipt;
            if (!saveToFile()) {
                receipts = backup; // Khôi phục snapshot RAM khi ghi tệp thất bại
                return false;
            }
            return true;
        }
    }
    std::cerr << "[Canh bao] Khong tim thay phieu nhap ID: " << updatedReceipt.getID() << std::endl;
    return false;
}

// Xóa phiếu nhập kho theo ID (rollback snapshot RAM nếu ghi tệp thất bại)
inline bool StockReceiptRepository::deleteReceipt(const std::string& id) {
    for (int i = 0; i < receipts.getSize(); ++i) {
        if (receipts[i].getID() == id) {
            Vector<ImportReceipt> backup = receipts;
            receipts.removeAt(i);
            if (!saveToFile()) {
                receipts = backup; // Khôi phục snapshot RAM khi ghi tệp thất bại
                return false;
            }
            return true;
        }
    }
    std::cerr << "[Canh bao] Khong tim thay phieu nhap ID de xoa: " << id << std::endl;
    return false;
}

inline bool StockReceiptRepository::existsById(const std::string& id) const {
    return findById(id) != nullptr;
}

#endif // STOCKRECEIPTREPOSITORY_H
