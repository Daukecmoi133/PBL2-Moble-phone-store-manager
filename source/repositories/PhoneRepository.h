/**
 * @file PhoneRepository.h
 * @brief Tầng truy xuất dữ liệu sản phẩm điện thoại (Phone) và thông số kỹ thuật chi tiết.
 *
 * - Tệp dữ liệu quản lý:
 *   + `data/Device/Products.txt` (9 cột theo `SchemaHelper::PRODUCTS_HEADER`).
 *   + `data/Device/Thongsokythuat.txt` (khối văn bản nhiều dòng chứa thông số kỹ thuật chi tiết
 *     gắn theo mã sản phẩm `PHN-xxxxxx|`).
 * - Cấu trúc lưu trên RAM: `Vector<Phone>` (lưu trực tiếp theo giá trị).
 * - Cơ chế toàn vẹn dữ liệu: Ghi nguyên tử (Atomic Write qua `FileHelper::atomicWrite`) cho cả
 *   2 tệp, rollback snapshot RAM và hoàn tác `Products.txt` nếu ghi `Thongsokythuat.txt` thất bại;
 *   hỗ trợ lọc UTF-8 BOM và kiểm tra header qua `SchemaHelper::inspectFirstLine`.
 */
#ifndef PHONEREPOSITORY_H
#define PHONEREPOSITORY_H

#include <iostream>
#include <fstream>
#include <string>
#include "../models/Phone.h"
#include "../core/Vector.h"
#include "../utils/StringHelper.h"
#include "../utils/PathHelper.h"
#include "../utils/FileHelper.h"
#include "../utils/SchemaHelper.h"

/**
 * @class PhoneRepository
 * @brief Quản lý nạp, lưu và CRUD danh sách sản phẩm điện thoại từ `Products.txt` và `Thongsokythuat.txt`.
 *
 * Các phép tìm kiếm theo ID, tên sản phẩm và hãng sản xuất sử dụng duyệt tuyến tính O(N).
 */
class PhoneRepository {
private:
    std::string filePath;               // Đường dẫn đã chuẩn hóa tới Products.txt
    std::string specificationsFilePath; // Đường dẫn đã chuẩn hóa tới Thongsokythuat.txt
    Vector<Phone> phones;               // Danh sách sản phẩm lưu trên RAM

    // Tạo tệp Products.txt mới kèm header chuẩn 9 cột khi tệp chưa tồn tại
    bool createEmptyFile() const;

    // Nạp khối thông số kỹ thuật chi tiết từ Thongsokythuat.txt và ghép vào từng Phone theo ID
    void loadDetailedSpecifications();

public:
    // Khởi tạo Repository và chuẩn hóa đường dẫn 2 tệp dữ liệu qua PathHelper
    PhoneRepository(
        std::string path = "data/Device/Products.txt",
        std::string specsPath = "data/Device/Thongsokythuat.txt");

    // Nạp sản phẩm từ Products.txt và thông số chi tiết từ Thongsokythuat.txt vào RAM;
    // xử lý UTF-8 BOM, CRLF và kiểm tra header qua SchemaHelper
    bool loadFromFile();

    // Ghi toàn bộ danh sách sản phẩm xuống Products.txt qua Atomic Write (O(N))
    bool saveToFile() const;
    const std::string& getFilePath() const { return filePath; }
    const std::string& getSpecificationsFilePath() const { return specificationsFilePath; }

    // Truy xuất toàn bộ danh sách sản phẩm trên RAM (O(1))
    const Vector<Phone>& getAll() const;
    Vector<Phone>& getAll();

    // Tìm sản phẩm theo ID; trả về con trỏ vào phần tử trên RAM hoặc nullptr (O(N))
    Phone* findById(const std::string& id);
    const Phone* findById(const std::string& id) const;

    // Tìm kiếm sản phẩm theo tên chứa từ khóa, không phân biệt hoa thường (O(N))
    Vector<Phone> searchByName(const std::string& keyword) const;

    // Lọc sản phẩm theo hãng sản xuất, không phân biệt hoa thường (O(N))
    Vector<Phone> findByBrand(const std::string& brand) const;

    // CRUD kèm đồng bộ ngay cả 2 tệp và rollback snapshot RAM nếu ghi đĩa thất bại (O(N))
    bool addPhone(const Phone& phone);
    bool updatePhone(const Phone& updatedPhone);
    bool deletePhone(const std::string& id);

    // Ghi thông số kỹ thuật chi tiết xuống Thongsokythuat.txt qua Atomic Write (O(N))
    bool saveDetailedSpecifications() const;

    // Kiểm tra mã sản phẩm đã tồn tại hay chưa (O(N))
    bool existsById(const std::string& id) const;
};

// ================= CÀI ĐẶT CHI TIẾT =================

// Tạo tệp Products.txt mới với dòng tiêu đề chuẩn 9 cột
inline bool PhoneRepository::createEmptyFile() const {
    return FileHelper::createEmptyFileWithHeader(
        filePath,
        SchemaHelper::PRODUCTS_HEADER
    );
}

inline PhoneRepository::PhoneRepository(std::string path, std::string specsPath)
    : filePath(PathHelper::resolveDataPath(path)),
      specificationsFilePath(PathHelper::resolveDataPath(specsPath)) {}

// Nạp dữ liệu từ Products.txt vào RAM rồi ghép thêm thông số chi tiết từ Thongsokythuat.txt:
// - Tự tạo tệp rỗng kèm header nếu Products.txt chưa tồn tại.
// - Lọc UTF-8 BOM, kiểm tra dòng đầu qua SchemaHelper, bỏ qua dòng lỗi định dạng.
inline bool PhoneRepository::loadFromFile() {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        std::cerr << "[Canh bao] Khong the mo file: " << filePath
                  << ". Dang tao file moi..." << std::endl;
        return createEmptyFile();
    }

    phones.clear();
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
                SchemaHelper::PRODUCTS_HEADER,
                {},
                filePath,
                [](const std::string& l) {
                    return SchemaHelper::looksLikePrefixedRecord(l, "PHN");
                });
            if (kind != SchemaHelper::FirstLineKind::DATA_ROW) {
                continue;
            }
        }

        try {
            Phone p = Phone::fromFileLine(line);
            if (!p.getID().empty()) {
                phones.push_back(p);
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
    loadDetailedSpecifications();
    return true;
}

// Ghép mỗi khối thông số kỹ thuật chi tiết từ Thongsokythuat.txt vào sản phẩm có ID tương ứng.
// Nội dung chi tiết được lưu ở trường riêng của Phone, không ghi đè cột specifications tóm tắt
// trong Products.txt. Độ phức tạp: O(L * N) với L là số khối ID trong tệp thông số.
inline void PhoneRepository::loadDetailedSpecifications() {
    std::ifstream file(specificationsFilePath);
    if (!file.is_open()) {
        std::cerr << "[Canh bao] Khong the mo file thong so ky thuat: "
                  << specificationsFilePath << std::endl;
        return;
    }

    Phone* currentPhone = nullptr;
    std::string details;
    std::string line;
    int lineNum = 0;

    auto saveCurrentDetails = [&]() {
        if (currentPhone != nullptr) {
            while (!details.empty() &&
                   (details.back() == '\n' || details.back() == '\r')) {
                details.pop_back();
            }
            currentPhone->setDetailedSpecifications(details);
        }
        details.clear();
    };

    while (std::getline(file, line)) {
        ++lineNum;
        if (lineNum == 1) StringHelper::stripUtf8Bom(line);
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        const std::string trimmedLine = StringHelper::trim(line);
        if (trimmedLine.empty()) {
            if (currentPhone != nullptr) {
                details += '\n';
            }
            continue;
        }

        const std::size_t separator = trimmedLine.find('|');
        const std::string candidateId =
            StringHelper::trim(trimmedLine.substr(0, separator));
        Phone* matchedPhone = nullptr;

        if (separator != std::string::npos) {
            matchedPhone = findById(candidateId);
        } else if (separator == std::string::npos) {
            matchedPhone = findById(trimmedLine);
        }
        const bool hasIdMarker =
            separator != std::string::npos &&
            StringHelper::trim(trimmedLine.substr(separator + 1)).empty();

        if (hasIdMarker || matchedPhone != nullptr) {
            saveCurrentDetails();
            currentPhone = matchedPhone;
            if (currentPhone == nullptr) {
                std::cerr << "[Canh bao] Khong tim thay san pham ID "
                          << candidateId << " cho thong so tai dong "
                          << lineNum << " trong " << specificationsFilePath
                          << std::endl;
            } else if (separator != std::string::npos && !hasIdMarker) {
                details += trimmedLine.substr(separator + 1);
                details += '\n';
            }
            continue;
        }

        if (currentPhone != nullptr) {
            details += line;
            details += '\n';
        }
    }

    saveCurrentDetails();
}

// Ghi toàn bộ danh sách sản phẩm xuống Products.txt qua cơ chế Atomic Write (O(N))
inline bool PhoneRepository::saveToFile() const {
    return FileHelper::atomicWrite(filePath, [&](std::ofstream& file) {
        // Ghi dòng tiêu đề chuẩn 9 cột
        file << SchemaHelper::PRODUCTS_HEADER << "\n";
        for (int i = 0; i < phones.getSize(); ++i) {
            file << phones[i].toFileString() << "\n";
        }
        return file.good();
    });
}

inline const Vector<Phone>& PhoneRepository::getAll() const { return phones; }
inline Vector<Phone>& PhoneRepository::getAll() { return phones; }

// Tìm Phone theo ID bằng duyệt tuyến tính O(N)
inline Phone* PhoneRepository::findById(const std::string& id) {
    for (int i = 0; i < phones.getSize(); ++i) {
        if (phones[i].getID() == id) return &phones[i];
    }
    return nullptr;
}

inline const Phone* PhoneRepository::findById(const std::string& id) const {
    for (int i = 0; i < phones.getSize(); ++i) {
        if (phones[i].getID() == id) return &phones[i];
    }
    return nullptr;
}

// Tìm kiếm theo tên sản phẩm, không phân biệt hoa thường (O(N))
inline Vector<Phone> PhoneRepository::searchByName(const std::string& keyword) const {
    Vector<Phone> result;
    for (int i = 0; i < phones.getSize(); ++i) {
        if (StringHelper::containsIgnoreCase(phones[i].getName(), keyword)) {
            result.push_back(phones[i]);
        }
    }
    return result;
}

// Lọc sản phẩm theo hãng sản xuất, không phân biệt hoa thường (O(N))
inline Vector<Phone> PhoneRepository::findByBrand(const std::string& brand) const {
    Vector<Phone> result;
    for (int i = 0; i < phones.getSize(); ++i) {
        if (StringHelper::containsIgnoreCase(phones[i].getBrand(), brand)) {
            result.push_back(phones[i]);
        }
    }
    return result;
}

// Thêm sản phẩm mới và đồng bộ xuống cả Products.txt lẫn Thongsokythuat.txt;
// rollback snapshot RAM (và hoàn tác Products.txt) nếu bất kỳ bước ghi đĩa nào thất bại
inline bool PhoneRepository::addPhone(const Phone& phone) {
    if (existsById(phone.getID())) {
        std::cerr << "[Canh bao] ID da ton tai: " << phone.getID() << std::endl;
        return false;
    }
    // Lưu snapshot RAM để rollback nếu ghi tệp thất bại
    Vector<Phone> backup = phones;
    phones.push_back(phone);
    if (!saveToFile()) {
        phones = backup; // Khôi phục snapshot RAM
        return false;
    }
    if (!phone.getDetailedSpecifications().empty() && !saveDetailedSpecifications()) {
        phones = backup;
        saveToFile();
        return false;
    }
    return true;
}

// Cập nhật sản phẩm theo ID (giữ lại thông số chi tiết cũ nếu bản cập nhật bỏ trống);
// rollback snapshot RAM và tệp Products.txt nếu ghi đĩa thất bại
inline bool PhoneRepository::updatePhone(const Phone& updatedPhone) {
    for (int i = 0; i < phones.getSize(); ++i) {
        if (phones[i].getID() == updatedPhone.getID()) {
            // Lưu snapshot RAM để rollback nếu ghi tệp thất bại
            Vector<Phone> backup = phones;
            Phone replacement = updatedPhone;
            if (replacement.getDetailedSpecifications().empty()) {
                replacement.setDetailedSpecifications(
                    phones[i].getDetailedSpecifications());
            }
            phones[i] = replacement;
            if (!saveToFile()) {
                phones = backup; // Khôi phục snapshot RAM
                return false;
            }
            if (!saveDetailedSpecifications()) {
                phones = backup;
                saveToFile();
                return false;
            }
            return true;
        }
    }
    std::cerr << "[Canh bao] Khong tim thay ID de cap nhat: " << updatedPhone.getID() << std::endl;
    return false;
}

// Lưu thông số kỹ thuật chi tiết xuống tệp Thongsokythuat.txt qua Atomic Write (O(N))
inline bool PhoneRepository::saveDetailedSpecifications() const {
    if (specificationsFilePath.empty()) return true;
    return FileHelper::atomicWrite(specificationsFilePath, [&](std::ofstream& file) {
        for (int i = 0; i < phones.getSize(); ++i) {
            const std::string& specs = phones[i].getDetailedSpecifications();
            if (!specs.empty()) {
                file << phones[i].getID() << "|\n";
                file << specs;
                if (specs.back() != '\n') {
                    file << "\n";
                }
            }
        }
        return file.good();
    });
}

// Xóa sản phẩm theo ID và đồng bộ xuống đĩa; rollback RAM và Products.txt nếu ghi tệp lỗi
inline bool PhoneRepository::deletePhone(const std::string& id) {
    for (int i = 0; i < phones.getSize(); ++i) {
        if (phones[i].getID() == id) {
            // Lưu snapshot RAM để rollback nếu ghi tệp thất bại
            Vector<Phone> backup = phones;
            bool hadDetails = !phones[i].getDetailedSpecifications().empty();
            phones.removeAt(i);
            if (!saveToFile()) {
                phones = backup; // Khôi phục snapshot RAM
                return false;
            }
            if (hadDetails && !saveDetailedSpecifications()) {
                phones = backup;
                saveToFile();
                return false;
            }
            return true;
        }
    }
    std::cerr << "[Canh bao] Khong tim thay ID de xoa: " << id << std::endl;
    return false;
}

// Kiểm tra mã sản phẩm có tồn tại trong danh sách hay không (O(N))
inline bool PhoneRepository::existsById(const std::string& id) const {
    return findById(id) != nullptr;
}

#endif // PHONEREPOSITORY_H
