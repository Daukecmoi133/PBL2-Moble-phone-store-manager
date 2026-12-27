/**
 * @file DiscountRepository.h
 * @brief Tầng truy xuất dữ liệu mã giảm giá (DiscountCode).
 *
 * - Tệp dữ liệu quản lý: `data/PAY/Discount.txt` (theo `SchemaHelper::DISCOUNTS_HEADER`).
 * - Cấu trúc lưu trên RAM: `Vector<DiscountCode>` (lưu trực tiếp theo giá trị).
 * - Cơ chế toàn vẹn dữ liệu: Ghi nguyên tử (Atomic Write qua `FileHelper::atomicWrite`) và
 *   rollback snapshot RAM khi ghi tệp lỗi; lọc UTF-8 BOM và kiểm tra header qua `SchemaHelper`;
 *   chỉ khởi tạo dữ liệu mẫu (seed) đúng một lần khi tệp chưa tồn tại.
 */
#ifndef DISCOUNTREPOSITORY_H
#define DISCOUNTREPOSITORY_H

#include <iostream>
#include <fstream>
#include <string>
#include "../models/DiscountCode.h"
#include "../core/Vector.h"
#include "../utils/AppClock.h"
#include "../utils/StringHelper.h"
#include "../utils/PathHelper.h"
#include "../utils/FileHelper.h"
#include "../utils/SchemaHelper.h"

/**
 * @class DiscountRepository
 * @brief Quản lý nạp, lưu và CRUD danh sách mã giảm giá từ tệp `Discount.txt`.
 *
 * Các thao tác tra cứu theo mã code và lọc mã còn hiệu lực có độ phức tạp tuyến tính O(N).
 */
class DiscountRepository {
private:
    std::string filePath;           // Đường dẫn đã chuẩn hóa tới Discount.txt
    Vector<DiscountCode> discounts; // Danh sách mã giảm giá trên RAM

    // Tạo tệp mới kèm header chuẩn khi cần khôi phục tệp rỗng
    bool createEmptyFile() const;

public:
    // Khởi tạo Repository và chuẩn hóa đường dẫn tệp qua PathHelper
    DiscountRepository(std::string path = "data/PAY/Discount.txt");

    // Nạp dữ liệu từ tệp vào RAM (O(N^2) do kiểm tra trùng mã); tự seed 1 lần nếu tệp chưa tồn tại
    bool loadFromFile();

    // Ghi toàn bộ danh sách RAM xuống tệp qua Atomic Write (O(N))
    bool saveToFile() const;
    const std::string& getFilePath() const { return filePath; }

    // Truy xuất toàn bộ danh sách mã giảm giá trên RAM (O(1))
    const Vector<DiscountCode>& getAll() const;
    Vector<DiscountCode>& getAll();

    // Tìm mã giảm giá theo chuỗi code (O(N))
    DiscountCode* findByCode(const std::string& code);
    const DiscountCode* findByCode(const std::string& code) const;

    // Lọc các mã giảm giá còn hiệu lực tại thời điểm hiện tại theo AppClock::now() (O(N))
    Vector<DiscountCode> findValidCodes() const;

    // CRUD kèm ghi tệp ngay và rollback snapshot RAM nếu ghi đĩa thất bại (O(N))
    bool addDiscount(const DiscountCode& dc);
    bool updateDiscount(const DiscountCode& updatedDc);
    bool deleteDiscount(const std::string& code);

    // Kiểm tra mã giảm giá đã tồn tại hay chưa (O(N))
    bool existsByCode(const std::string& code) const;
};

// ================= CÀI ĐẶT CHI TIẾT =================

// Tạo tệp Discount.txt mới với dòng tiêu đề chuẩn
inline bool DiscountRepository::createEmptyFile() const {
    return FileHelper::createEmptyFileWithHeader(
        filePath,
        SchemaHelper::DISCOUNTS_HEADER
    );
}

inline DiscountRepository::DiscountRepository(std::string path)
    : filePath(PathHelper::resolveDataPath(path)) {}

// Nạp dữ liệu từ Discount.txt vào RAM:
// - Phân biệt 3 trường hợp: tệp chưa tồn tại (seed dữ liệu mẫu 1 lần), tệp rỗng 0 dòng (ghi lại header),
//   và tệp hợp lệ nhưng đã xóa hết bản ghi (giữ nguyên danh sách rỗng, không seed lại).
// - Xử lý UTF-8 BOM, CRLF, kiểm tra dòng đầu qua SchemaHelper và loại bỏ mã trùng lặp.
inline bool DiscountRepository::loadFromFile() {
    std::error_code ec;
    bool fileExisted = std::filesystem::exists(filePath, ec);

    if (!fileExisted) {
        // Tệp chưa từng tồn tại: khởi tạo dữ liệu mẫu chuẩn ban đầu và lưu xuống đĩa
        discounts.clear();
        discounts.push_back(DiscountCode("SALE10", DiscountType::PERCENTAGE, 10.0,
            DateTime(2026, 1, 1, 0, 0, 0), DateTime(2026, 12, 31, 23, 59, 59),
            5000000.0, 500000.0, 100, 12));
        discounts.push_back(DiscountCode("GIAM500K", DiscountType::FIXED_AMOUNT, 500000.0,
            DateTime(2026, 1, 1, 0, 0, 0), DateTime(2026, 11, 30, 23, 59, 59),
            10000000.0, 500000.0, 200, 35));
        discounts.push_back(DiscountCode("VIP2026", DiscountType::PERCENTAGE, 15.0,
            DateTime(2026, 1, 1, 0, 0, 0), DateTime(2026, 12, 31, 23, 59, 59),
            20000000.0, 1500000.0, 50, 5));
        discounts.push_back(DiscountCode("EXPIRED2025", DiscountType::FIXED_AMOUNT, 200000.0,
            DateTime(2024, 1, 1, 0, 0, 0), DateTime(2025, 1, 1, 23, 59, 59),
            2000000.0, 200000.0, 50, 50));
        return saveToFile();
    }

    std::ifstream file(filePath);
    if (!file.is_open()) {
        std::cerr << "[Canh bao] Khong the mo file: " << filePath << std::endl;
        return false;
    }

    discounts.clear();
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
                SchemaHelper::DISCOUNTS_HEADER,
                {},
                filePath,
                [](const std::string& l) {
                    if (l.find('|') != std::string::npos) {
                        Vector<std::string> p = TextCodec::splitFields(l, '|');
                        if (p.getSize() >= 9) {
                            std::string t = StringHelper::trim(p[1]);
                            return (t == "0" || t == "1");
                        }
                        return false;
                    }
                    std::istringstream ss(l);
                    std::string c;
                    int tp = -1;
                    double v = 0;
                    return static_cast<bool>(ss >> c >> tp >> v);
                });
            if (kind != SchemaHelper::FirstLineKind::DATA_ROW) {
                continue;
            }
        }

        try {
            DiscountCode dc = DiscountCode::fromFileLine(line);
            if (!dc.getCode().empty()) {
                if (existsByCode(dc.getCode())) {
                    std::cerr << "[Canh bao] Bo qua ma giam gia trung lap tai dong " << lineNum
                              << " trong " << filePath << ": " << dc.getCode() << std::endl;
                } else {
                    discounts.push_back(dc);
                }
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

    // Nếu tệp đã tồn tại nhưng rỗng hoàn toàn (0 dòng), ghi lại dòng header chuẩn
    if (lineNum == 0) {
        createEmptyFile();
    }
    // Nếu tệp có header nhưng 0 bản ghi: người dùng đã chủ động xóa hết mã, giữ nguyên không seed lại

    return true;
}

// Ghi toàn bộ danh sách mã giảm giá xuống tệp qua Atomic Write (O(N))
inline bool DiscountRepository::saveToFile() const {
    return FileHelper::atomicWrite(filePath, [&](std::ofstream& file) {
        file << SchemaHelper::DISCOUNTS_HEADER << "\n";
        for (int i = 0; i < discounts.getSize(); ++i) {
            file << discounts[i].toFileString() << "\n";
        }
        return file.good();
    });
}

inline const Vector<DiscountCode>& DiscountRepository::getAll() const { return discounts; }
inline Vector<DiscountCode>& DiscountRepository::getAll() { return discounts; }

// Tìm DiscountCode theo mã code (duyệt tuyến tính O(N))
inline DiscountCode* DiscountRepository::findByCode(const std::string& code) {
    for (int i = 0; i < discounts.getSize(); ++i) {
        if (discounts[i].getCode() == code) return &discounts[i];
    }
    return nullptr;
}

inline const DiscountCode* DiscountRepository::findByCode(const std::string& code) const {
    for (int i = 0; i < discounts.getSize(); ++i) {
        if (discounts[i].getCode() == code) return &discounts[i];
    }
    return nullptr;
}

// Lọc các mã giảm giá còn hiệu lực tại thời điểm hiện tại (O(N))
inline Vector<DiscountCode> DiscountRepository::findValidCodes() const {
    Vector<DiscountCode> result;
    DateTime now = AppClock::now();
    for (int i = 0; i < discounts.getSize(); ++i) {
        if (discounts[i].isValid(now)) {
            result.push_back(discounts[i]);
        }
    }
    return result;
}

// Thêm mã giảm giá mới (rollback snapshot RAM nếu ghi tệp thất bại)
inline bool DiscountRepository::addDiscount(const DiscountCode& dc) {
    if (existsByCode(dc.getCode())) {
        std::cerr << "[Canh bao] Ma giam gia da ton tai: " << dc.getCode() << std::endl;
        return false;
    }
    Vector<DiscountCode> backup = discounts;
    discounts.push_back(dc);
    if (!saveToFile()) {
        discounts = backup; // Khôi phục snapshot RAM khi ghi tệp thất bại
        return false;
    }
    return true;
}

// Cập nhật mã giảm giá theo code (rollback snapshot RAM nếu ghi tệp thất bại)
inline bool DiscountRepository::updateDiscount(const DiscountCode& updatedDc) {
    for (int i = 0; i < discounts.getSize(); ++i) {
        if (discounts[i].getCode() == updatedDc.getCode()) {
            Vector<DiscountCode> backup = discounts;
            discounts[i] = updatedDc;
            if (!saveToFile()) {
                discounts = backup; // Khôi phục snapshot RAM khi ghi tệp thất bại
                return false;
            }
            return true;
        }
    }
    std::cerr << "[Canh bao] Khong tim thay ma de cap nhat: " << updatedDc.getCode() << std::endl;
    return false;
}

// Xóa mã giảm giá theo code (rollback snapshot RAM nếu ghi tệp thất bại)
inline bool DiscountRepository::deleteDiscount(const std::string& code) {
    for (int i = 0; i < discounts.getSize(); ++i) {
        if (discounts[i].getCode() == code) {
            Vector<DiscountCode> backup = discounts;
            discounts.removeAt(i);
            if (!saveToFile()) {
                discounts = backup; // Khôi phục snapshot RAM khi ghi tệp thất bại
                return false;
            }
            return true;
        }
    }
    std::cerr << "[Canh bao] Khong tim thay ma de xoa: " << code << std::endl;
    return false;
}

inline bool DiscountRepository::existsByCode(const std::string& code) const {
    return findByCode(code) != nullptr;
}

#endif // DISCOUNTREPOSITORY_H
