/**
 * @file SupplierRepository.h
 * @brief Tầng truy xuất dữ liệu nhà cung cấp (Supplier).
 *
 * - Tệp dữ liệu quản lý: `data/people/Suppliers.txt` (theo `SchemaHelper::SUPPLIERS_HEADER`).
 * - Cấu trúc lưu trên RAM: `Vector<Supplier>` (lưu trực tiếp theo giá trị).
 * - Cơ chế toàn vẹn dữ liệu: Ghi nguyên tử (Atomic Write qua `FileHelper::atomicWrite`) và
 *   rollback snapshot RAM khi ghi đĩa thất bại; lọc UTF-8 BOM và kiểm tra header qua
 *   `SchemaHelper::inspectFirstLine`.
 */
#ifndef SUPPLIERREPOSITORY_H
#define SUPPLIERREPOSITORY_H

#include <iostream>
#include <fstream>
#include <string>
#include "../models/Supplier.h"
#include "../core/Vector.h"
#include "../utils/StringHelper.h"
#include "../utils/PathHelper.h"
#include "../utils/FileHelper.h"
#include "../utils/SchemaHelper.h"

/**
 * @class SupplierRepository
 * @brief Quản lý nạp, lưu và CRUD danh sách nhà cung cấp từ tệp `Suppliers.txt`.
 *
 * Các phép tra cứu theo ID và tìm kiếm theo tên công ty có độ phức tạp tuyến tính O(N).
 */
class SupplierRepository {
private:
    std::string filePath;       // Đường dẫn đã chuẩn hóa tới Suppliers.txt
    Vector<Supplier> suppliers; // Danh sách nhà cung cấp lưu trên RAM

    // Tạo tệp Suppliers.txt mới kèm header chuẩn khi tệp chưa tồn tại
    bool createEmptyFile() const;

public:
    // Khởi tạo Repository và chuẩn hóa đường dẫn tệp qua PathHelper
    SupplierRepository(std::string path = "data/people/Suppliers.txt");

    // Nạp toàn bộ nhà cung cấp từ tệp vào RAM (O(N)); xử lý UTF-8 BOM, CRLF và kiểm tra header
    bool loadFromFile();

    // Ghi toàn bộ danh sách RAM xuống tệp qua cơ chế Atomic Write (O(N))
    bool saveToFile() const;
    const std::string& getFilePath() const { return filePath; }

    // Truy xuất toàn bộ danh sách nhà cung cấp trên RAM (O(1))
    const Vector<Supplier>& getAll() const;
    Vector<Supplier>& getAll();

    // Tìm nhà cung cấp theo ID (O(N))
    Supplier* findById(const std::string& id);
    const Supplier* findById(const std::string& id) const;

    // Tìm kiếm nhà cung cấp theo tên công ty chứa từ khóa, không phân biệt hoa thường (O(N))
    Vector<Supplier> searchByCompanyName(const std::string& keyword) const;

    // CRUD kèm đồng bộ đĩa ngay và rollback snapshot RAM nếu ghi tệp thất bại (O(N))
    bool addSupplier(const Supplier& sup);
    bool updateSupplier(const Supplier& updatedSup);
    bool deleteSupplier(const std::string& id);

    // Kiểm tra mã nhà cung cấp đã tồn tại hay chưa (O(N))
    bool existsById(const std::string& id) const;
};

// ================= CÀI ĐẶT CHI TIẾT =================

// Tạo tệp Suppliers.txt mới với dòng tiêu đề chuẩn
inline bool SupplierRepository::createEmptyFile() const {
    return FileHelper::createEmptyFileWithHeader(
        filePath,
        SchemaHelper::SUPPLIERS_HEADER
    );
}

inline SupplierRepository::SupplierRepository(std::string path)
    : filePath(PathHelper::resolveDataPath(path)) {}

// Nạp dữ liệu từ Suppliers.txt vào RAM (O(N)):
// - Tự tạo tệp rỗng kèm header nếu chưa tồn tại.
// - Lọc UTF-8 BOM, nhận diện header qua SchemaHelper, bỏ qua dòng lỗi định dạng.
inline bool SupplierRepository::loadFromFile() {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        std::cerr << "[Canh bao] Khong the mo file: " << filePath
                  << ". Dang tao file moi..." << std::endl;
        return createEmptyFile();
    }

    suppliers.clear();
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
                SchemaHelper::SUPPLIERS_HEADER,
                {},
                filePath,
                [](const std::string& l) {
                    return SchemaHelper::looksLikePrefixedRecord(l, "SUP");
                });
            if (kind != SchemaHelper::FirstLineKind::DATA_ROW) {
                continue;
            }
        }

        try {
            Supplier sup = Supplier::fromFileLine(line);
            if (!sup.getID().empty()) {
                suppliers.push_back(sup);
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

// Ghi toàn bộ danh sách nhà cung cấp xuống tệp qua Atomic Write (O(N))
inline bool SupplierRepository::saveToFile() const {
    return FileHelper::atomicWrite(filePath, [&](std::ofstream& file) {
        file << SchemaHelper::SUPPLIERS_HEADER << "\n";
        for (int i = 0; i < suppliers.getSize(); ++i) {
            file << suppliers[i].toFileString() << "\n";
        }
        return file.good();
    });
}

inline const Vector<Supplier>& SupplierRepository::getAll() const { return suppliers; }
inline Vector<Supplier>& SupplierRepository::getAll() { return suppliers; }

// Tìm Supplier theo ID (duyệt tuyến tính O(N))
inline Supplier* SupplierRepository::findById(const std::string& id) {
    for (int i = 0; i < suppliers.getSize(); ++i) {
        if (suppliers[i].getID() == id) return &suppliers[i];
    }
    return nullptr;
}

inline const Supplier* SupplierRepository::findById(const std::string& id) const {
    for (int i = 0; i < suppliers.getSize(); ++i) {
        if (suppliers[i].getID() == id) return &suppliers[i];
    }
    return nullptr;
}

// Tìm kiếm theo tên công ty, không phân biệt hoa thường (O(N))
inline Vector<Supplier> SupplierRepository::searchByCompanyName(const std::string& keyword) const {
    Vector<Supplier> result;
    for (int i = 0; i < suppliers.getSize(); ++i) {
        if (StringHelper::containsIgnoreCase(suppliers[i].getCompanyName(), keyword)) {
            result.push_back(suppliers[i]);
        }
    }
    return result;
}

// Thêm nhà cung cấp mới (rollback snapshot RAM nếu ghi tệp thất bại)
inline bool SupplierRepository::addSupplier(const Supplier& sup) {
    if (existsById(sup.getID())) {
        std::cerr << "[Canh bao] ID nha cung cap da ton tai: " << sup.getID() << std::endl;
        return false;
    }
    Vector<Supplier> backup = suppliers;
    suppliers.push_back(sup);
    if (!saveToFile()) {
        suppliers = backup; // Khôi phục snapshot RAM khi ghi tệp thất bại
        return false;
    }
    return true;
}

// Cập nhật nhà cung cấp theo ID (rollback snapshot RAM nếu ghi tệp thất bại)
inline bool SupplierRepository::updateSupplier(const Supplier& updatedSup) {
    for (int i = 0; i < suppliers.getSize(); ++i) {
        if (suppliers[i].getID() == updatedSup.getID()) {
            Vector<Supplier> backup = suppliers;
            suppliers[i] = updatedSup;
            if (!saveToFile()) {
                suppliers = backup; // Khôi phục snapshot RAM khi ghi tệp thất bại
                return false;
            }
            return true;
        }
    }
    std::cerr << "[Canh bao] Khong tim thay NCC ID: " << updatedSup.getID() << std::endl;
    return false;
}

// Xóa nhà cung cấp theo ID (rollback snapshot RAM nếu ghi tệp thất bại)
inline bool SupplierRepository::deleteSupplier(const std::string& id) {
    for (int i = 0; i < suppliers.getSize(); ++i) {
        if (suppliers[i].getID() == id) {
            Vector<Supplier> backup = suppliers;
            suppliers.removeAt(i);
            if (!saveToFile()) {
                suppliers = backup; // Khôi phục snapshot RAM khi ghi tệp thất bại
                return false;
            }
            return true;
        }
    }
    std::cerr << "[Canh bao] Khong tim thay NCC ID de xoa: " << id << std::endl;
    return false;
}

inline bool SupplierRepository::existsById(const std::string& id) const {
    return findById(id) != nullptr;
}

#endif // SUPPLIERREPOSITORY_H
