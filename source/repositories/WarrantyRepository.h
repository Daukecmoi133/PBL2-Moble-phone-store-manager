/**
 * @file WarrantyRepository.h
 * @brief Tầng truy xuất dữ liệu hồ sơ bảo hành thiết bị theo IMEI (Warranty).
 *
 * - Tệp dữ liệu quản lý: `data/warranty/Warranties.txt` (theo `SchemaHelper::WARRANTIES_HEADER`).
 * - Cấu trúc lưu trên RAM: `Vector<Warranty>` (lưu trực tiếp theo giá trị).
 * - Cơ chế toàn vẹn dữ liệu: Ghi nguyên tử (Atomic Write qua `FileHelper::atomicWrite`) và
 *   rollback snapshot RAM khi ghi đĩa thất bại; lọc UTF-8 BOM và kiểm tra header qua
 *   `SchemaHelper::inspectFirstLine`.
 * - Trạng thái sử dụng: Không gắn trực tiếp trong luồng chính của ứng dụng mà hiện CHỈ được
 *   dùng trong `DataMigrator` để chuẩn hóa/chuyển đổi dữ liệu (luồng bảo hành chính sử dụng
 *   `WarrantyRequestRepository`).
 */
#ifndef WARRANTYREPOSITORY_H
#define WARRANTYREPOSITORY_H

#include <iostream>
#include <fstream>
#include <string>
#include "../models/Warranty.h"
#include "../core/Vector.h"
#include "../utils/StringHelper.h"
#include "../utils/PathHelper.h"
#include "../utils/FileHelper.h"
#include "../utils/SchemaHelper.h"

/**
 * @class WarrantyRepository
 * @brief Quản lý nạp, lưu và CRUD danh sách hồ sơ bảo hành trên tệp `Warranties.txt`.
 *
 * Các phép tìm kiếm theo ID, số IMEI, mã khách hàng và mã hóa đơn có độ phức tạp O(N).
 */
class WarrantyRepository {
private:
    std::string filePath;        // Đường dẫn đã chuẩn hóa tới Warranties.txt
    Vector<Warranty> warranties; // Danh sách hồ sơ bảo hành trên RAM

    // Tạo tệp Warranties.txt mới kèm header chuẩn khi tệp chưa tồn tại
    bool createEmptyFile() const;

public:
    // Khởi tạo Repository và chuẩn hóa đường dẫn tệp qua PathHelper
    WarrantyRepository(std::string path = "data/warranty/Warranties.txt");

    // Nạp toàn bộ hồ sơ bảo hành từ tệp vào RAM (O(N)); xử lý UTF-8 BOM, CRLF và kiểm tra header
    bool loadFromFile();

    // Ghi toàn bộ danh sách RAM xuống tệp qua cơ chế Atomic Write (O(N))
    bool saveToFile() const;
    const std::string& getFilePath() const { return filePath; }

    // Truy xuất toàn bộ danh sách hồ sơ bảo hành trên RAM (O(1))
    const Vector<Warranty>& getAll() const;
    Vector<Warranty>& getAll();

    // Tìm hồ sơ bảo hành theo ID (O(N))
    Warranty* findById(const std::string& id);
    const Warranty* findById(const std::string& id) const;

    // Tìm hồ sơ bảo hành theo số IMEI thiết bị (O(N))
    Warranty* findByImei(const std::string& imei);
    const Warranty* findByImei(const std::string& imei) const;

    // Lọc tất cả hồ sơ bảo hành theo mã khách hàng / mã hóa đơn (O(N))
    Vector<Warranty> findByCustomerId(const std::string& customerId) const;
    Vector<Warranty> findByInvoiceId(const std::string& invoiceId) const;

    // Kiểm tra mã hồ sơ bảo hành đã tồn tại hay chưa (O(N))
    bool existsById(const std::string& id) const;

    // CRUD kèm đồng bộ đĩa ngay và rollback snapshot RAM nếu ghi tệp thất bại (O(N))
    bool addWarranty(const Warranty& warranty);
    bool updateWarranty(const Warranty& updatedWarranty);
    bool deleteWarranty(const std::string& id);
};

// ================= CÀI ĐẶT CHI TIẾT =================

// Tạo tệp Warranties.txt mới với dòng tiêu đề chuẩn
inline bool WarrantyRepository::createEmptyFile() const {
    return FileHelper::createEmptyFileWithHeader(
        filePath,
        SchemaHelper::WARRANTIES_HEADER
    );
}

inline WarrantyRepository::WarrantyRepository(std::string path)
    : filePath(PathHelper::resolveDataPath(path)) {}

// Nạp dữ liệu từ Warranties.txt vào RAM (O(N)):
// - Tự tạo tệp rỗng kèm header nếu chưa tồn tại.
// - Lọc UTF-8 BOM, nhận diện header qua SchemaHelper, bỏ qua dòng lỗi định dạng.
inline bool WarrantyRepository::loadFromFile() {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        std::cerr << "[Canh bao] Khong the mo file: " << filePath
                  << ". Dang tao file moi..." << std::endl;
        return createEmptyFile();
    }

    warranties.clear();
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
                SchemaHelper::WARRANTIES_HEADER,
                {},
                filePath,
                [](const std::string& l) {
                    return SchemaHelper::looksLikePrefixedRecord(l, "WAR");
                });
            if (kind != SchemaHelper::FirstLineKind::DATA_ROW) {
                continue;
            }
        }

        try {
            Warranty w = Warranty::fromFileLine(line);
            if (!w.getID().empty()) {
                warranties.push_back(w);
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

// Ghi toàn bộ danh sách hồ sơ bảo hành xuống tệp qua Atomic Write (O(N))
inline bool WarrantyRepository::saveToFile() const {
    return FileHelper::atomicWrite(filePath, [&](std::ofstream& file) {
        file << SchemaHelper::WARRANTIES_HEADER << "\n";
        for (int i = 0; i < warranties.getSize(); ++i) {
            file << warranties[i].toFileString() << "\n";
        }
        return file.good();
    });
}

inline const Vector<Warranty>& WarrantyRepository::getAll() const { return warranties; }
inline Vector<Warranty>& WarrantyRepository::getAll() { return warranties; }

// Tìm hồ sơ bảo hành theo ID (duyệt tuyến tính O(N))
inline Warranty* WarrantyRepository::findById(const std::string& id) {
    for (int i = 0; i < warranties.getSize(); ++i) {
        if (warranties[i].getID() == id) return &warranties[i];
    }
    return nullptr;
}

inline const Warranty* WarrantyRepository::findById(const std::string& id) const {
    for (int i = 0; i < warranties.getSize(); ++i) {
        if (warranties[i].getID() == id) return &warranties[i];
    }
    return nullptr;
}

// Tìm hồ sơ bảo hành theo số IMEI (duyệt tuyến tính O(N))
inline Warranty* WarrantyRepository::findByImei(const std::string& imei) {
    for (int i = 0; i < warranties.getSize(); ++i) {
        if (warranties[i].getImei() == imei) return &warranties[i];
    }
    return nullptr;
}

inline const Warranty* WarrantyRepository::findByImei(const std::string& imei) const {
    for (int i = 0; i < warranties.getSize(); ++i) {
        if (warranties[i].getImei() == imei) return &warranties[i];
    }
    return nullptr;
}

// Lọc tất cả hồ sơ bảo hành của một khách hàng (O(N))
inline Vector<Warranty> WarrantyRepository::findByCustomerId(const std::string& customerId) const {
    Vector<Warranty> result;
    for (int i = 0; i < warranties.getSize(); ++i) {
        if (warranties[i].getCustomerId() == customerId) {
            result.push_back(warranties[i]);
        }
    }
    return result;
}

// Lọc tất cả hồ sơ bảo hành theo mã hóa đơn (O(N))
inline Vector<Warranty> WarrantyRepository::findByInvoiceId(const std::string& invoiceId) const {
    Vector<Warranty> result;
    for (int i = 0; i < warranties.getSize(); ++i) {
        if (warranties[i].getInvoiceId() == invoiceId) {
            result.push_back(warranties[i]);
        }
    }
    return result;
}

inline bool WarrantyRepository::existsById(const std::string& id) const {
    return findById(id) != nullptr;
}

// Thêm hồ sơ bảo hành mới (rollback snapshot RAM nếu ghi tệp thất bại)
inline bool WarrantyRepository::addWarranty(const Warranty& warranty) {
    if (existsById(warranty.getID())) {
        std::cerr << "[Canh bao] ID ho so bao hanh da ton tai: " << warranty.getID() << std::endl;
        return false;
    }
    Vector<Warranty> backup = warranties;
    warranties.push_back(warranty);
    if (!saveToFile()) {
        warranties = backup; // Khôi phục snapshot RAM khi ghi tệp thất bại
        return false;
    }
    return true;
}

// Cập nhật hồ sơ bảo hành theo ID (rollback snapshot RAM nếu ghi tệp thất bại)
inline bool WarrantyRepository::updateWarranty(const Warranty& updatedWarranty) {
    for (int i = 0; i < warranties.getSize(); ++i) {
        if (warranties[i].getID() == updatedWarranty.getID()) {
            Vector<Warranty> backup = warranties;
            warranties[i] = updatedWarranty;
            if (!saveToFile()) {
                warranties = backup; // Khôi phục snapshot RAM khi ghi tệp thất bại
                return false;
            }
            return true;
        }
    }
    return false;
}

// Xóa hồ sơ bảo hành theo ID (rollback snapshot RAM nếu ghi tệp thất bại)
inline bool WarrantyRepository::deleteWarranty(const std::string& id) {
    for (int i = 0; i < warranties.getSize(); ++i) {
        if (warranties[i].getID() == id) {
            Vector<Warranty> backup = warranties;
            warranties.removeAt(i);
            if (!saveToFile()) {
                warranties = backup; // Khôi phục snapshot RAM khi ghi tệp thất bại
                return false;
            }
            return true;
        }
    }
    return false;
}

#endif // WARRANTYREPOSITORY_H
