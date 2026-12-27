/**
 * @file ProductImageRepository.h
 * @brief Tầng truy xuất dữ liệu ánh xạ ảnh sản phẩm (ProductImageRecord).
 *
 * - Tệp dữ liệu quản lý: `data/Device/ProductImage.txt` (4 cột chuẩn
 *   `productId|imagePath|isPrimary|displayOrder` theo `SchemaHelper::PRODUCT_IMAGES_HEADER`,
 *   tương thích ngược với định dạng legacy `id link`).
 * - Cấu trúc lưu trên RAM: `Vector<ProductImageRecord>` kết hợp chỉ mục băm một-nhiều
 *   `HashTable<std::string, Vector<size_t>>` ánh xạ `productId -> danh sách chỉ số ảnh`.
 * - Cơ chế toàn vẹn dữ liệu: Ghi nguyên tử (Atomic Write qua `FileHelper::atomicWrite`) khi
 *   gọi `saveToFile()`; các hàm thay đổi ảnh chỉ cập nhật trên RAM (caller chủ động gọi
 *   `saveToFile()` và quản lý rollback ở tầng Service nếu cần); lọc UTF-8 BOM và kiểm tra
 *   header V1/chuẩn qua `SchemaHelper::inspectFirstLine`.
 */
#ifndef PRODUCT_IMAGE_REPOSITORY_H
#define PRODUCT_IMAGE_REPOSITORY_H

#include <string>
#include <fstream>
#include <sstream>
#include <cctype>
#include <cstdio>
#include "../core/Algorithms.h"
#include "../core/HashTable.h"
#include "../core/Vector.h"
#include "../utils/StringHelper.h"
#include "../utils/PathHelper.h"
#include "../utils/FileHelper.h"
#include "../utils/TextCodec.h"
#include "../utils/SchemaHelper.h"

/**
 * @struct ProductImageRecord
 * @brief Bản ghi ánh xạ một hình ảnh gắn với một sản phẩm.
 */
struct ProductImageRecord {
    std::string productId; // Mã sản phẩm (ví dụ: PHN-000101)
    std::string imagePath; // Đường dẫn tương đối với data/, ví dụ "Device/productImages/oppo.png"
    int isPrimary = 1;     // Cờ ảnh đại diện chính (1: ảnh chính, 0: ảnh phụ)
    int displayOrder = 1;  // Thứ tự hiển thị tăng dần trên giao diện

    // Tuần tự hóa bản ghi sang định dạng 4 cột phân tách '|' (có escape qua TextCodec)
    std::string toFileLine() const {
        return TextCodec::escapeField(productId) + "|" +
               TextCodec::escapeField(imagePath) + "|" +
               std::to_string(isPrimary) + "|" +
               std::to_string(displayOrder);
    }

    // Giải tuần tự một dòng văn bản (hỗ trợ cả chuẩn '|' và định dạng legacy 'id link')
    static bool fromFileLine(const std::string& line, ProductImageRecord& out) {
        std::string trimmed = StringHelper::trim(line);
        if (trimmed.empty()) return false;

        // Bỏ qua dòng tiêu đề
        if (trimmed.rfind("productId|", 0) == 0 || trimmed == "productId" || trimmed == "id link") {
            return false;
        }

        // Định dạng chuẩn dấu pipe: productId|imagePath|isPrimary|displayOrder
        if (line.find('|') != std::string::npos) {
            Vector<std::string> parts = TextCodec::splitFields(line, '|');
            if (parts.getSize() >= 2) {
                try {
                    out.productId = StringHelper::trim(TextCodec::unescape(parts[0]));
                    out.imagePath = TextCodec::unescape(parts[1]);
                    out.isPrimary = (parts.getSize() >= 3 && !StringHelper::trim(parts[2]).empty())
                                        ? std::stoi(StringHelper::trim(parts[2]))
                                        : 1;
                    out.displayOrder = (parts.getSize() >= 4 && !StringHelper::trim(parts[3]).empty())
                                           ? std::stoi(StringHelper::trim(parts[3]))
                                           : 1;
                    return !out.productId.empty();
                } catch (...) {
                    return false;
                }
            }
        }

        // Định dạng legacy cách nhau khoảng trắng: id link (ví dụ: 101 oppo_reno_16_f_5g_bac.png)
        std::istringstream iss(trimmed);
        std::string id, path;
        if (iss >> id >> path) {
            // Bỏ qua dòng cấu hình thư mục tuyệt đối cũ (ví dụ: 100 C:\Users\...)
            if (id == "100" || path.find(':') != std::string::npos) return false;

            // Chuẩn hóa ID số sang mã chuẩn PHN-000101
            if (id.rfind("PHN-", 0) != 0 && !id.empty() && std::isdigit(static_cast<unsigned char>(id[0]))) {
                try {
                    int num = std::stoi(id);
                    char buf[32];
                    std::snprintf(buf, sizeof(buf), "PHN-%06d", num);
                    out.productId = buf;
                } catch (...) {
                    out.productId = id;
                }
            } else {
                out.productId = id;
            }

            // Nếu chỉ là tên file thì thêm tiền tố "Device/productImages/"
            if (path.find('/') == std::string::npos && path.find('\\') == std::string::npos) {
                out.imagePath = "Device/productImages/" + path;
            } else {
                out.imagePath = path;
            }
            out.isPrimary = 1;
            out.displayOrder = 1;
            return true;
        }

        return false;
    }
};

/**
 * @class ProductImageRepository
 * @brief Quản lý nạp, lưu và tra cứu danh sách ảnh của từng sản phẩm theo `productId`.
 *
 * Tra cứu nhóm ảnh theo `productId` đạt O(1) trung bình nhờ `HashTable`; các thao tác xóa
 * hoặc thay thế toàn bộ ảnh của sản phẩm chạy O(N) do cần lọc `Vector` và dựng lại chỉ mục.
 */
class ProductImageRepository {
private:
    std::string filePath;                                    // Đường dẫn tệp ProductImage.txt
    Vector<ProductImageRecord> records;                      // Toàn bộ bản ghi ảnh trên RAM
    HashTable<std::string, Vector<size_t>> indexByProductId; // Chỉ mục băm: productId -> danh sách chỉ số ảnh

    // Dựng lại toàn bộ chỉ mục băm sau khi xóa/thay đổi vị trí phần tử trong records (O(N))
    void rebuildIndex() {
        indexByProductId.clear();
        for (size_t i = 0; i < records.size(); ++i) {
            indexByProductId[records[i].productId].push_back(i);
        }
    }

public:
    // Khởi tạo Repository với đường dẫn tệp mặc định
    ProductImageRepository(std::string path = "data/Device/ProductImage.txt")
        : filePath(path) {}

    const std::string& getFilePath() const { return filePath; }
    std::string getResolvedFilePath() const { return PathHelper::resolveDataPath(filePath); }

    // Nạp dữ liệu từ tệp vào RAM và xây chỉ mục HashTable (O(N) trung bình);
    // xử lý UTF-8 BOM, CRLF, kiểm tra header chuẩn/V1 qua SchemaHelper và gộp bản ghi trùng đường dẫn ảnh
    bool loadFromFile() {
        records.clear();
        indexByProductId.clear();
        std::string resolvedPath = PathHelper::resolveDataPath(filePath);
        std::ifstream file(resolvedPath);
        if (!file.is_open()) {
            return false;
        }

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
                    SchemaHelper::PRODUCT_IMAGES_HEADER,
                    {SchemaHelper::PRODUCT_IMAGES_V1_HEADER},
                    resolvedPath,
                    [](const std::string& l) {
                        return SchemaHelper::looksLikePrefixedRecord(l, "PHN") ||
                               (!l.empty() && std::isdigit(static_cast<unsigned char>(l[0])));
                    });
                if (kind != SchemaHelper::FirstLineKind::DATA_ROW) {
                    continue;
                }
            }

            ProductImageRecord rec;
            if (ProductImageRecord::fromFileLine(line, rec)) {
                auto& bucket = indexByProductId[rec.productId];
                bool exists = false;
                for (size_t idx : bucket) {
                    if (records[idx].imagePath == rec.imagePath) {
                        records[idx] = rec;
                        exists = true;
                        break;
                    }
                }
                if (!exists) {
                    bucket.push_back(records.size());
                    records.push_back(rec);
                }
            }
        }
        return true;
    }

    // Ghi toàn bộ ánh xạ ảnh xuống tệp qua cơ chế Atomic Write (O(N))
    bool saveToFile() const {
        std::string resolvedPath = PathHelper::resolveDataPath(filePath);
        return FileHelper::atomicWrite(resolvedPath, [&](std::ofstream& out) {
            out << SchemaHelper::PRODUCT_IMAGES_HEADER << "\n";
            for (const auto& r : records) {
                out << r.toFileLine() << "\n";
            }
            return out.good();
        });
    }

    // Lấy toàn bộ ảnh của một sản phẩm, ưu tiên ảnh chính trước rồi theo displayOrder tăng dần.
    // Độ phức tạp: O(1) trung bình tìm bucket + O(K log K) sắp xếp với K là số ảnh của sản phẩm.
    Vector<ProductImageRecord> getImagesForProduct(const std::string& productId) const {
        Vector<ProductImageRecord> result;
        const Vector<size_t>* bucketPtr = indexByProductId.find(productId);
        if (bucketPtr != nullptr) {
            result.reserve(bucketPtr->size());
            for (size_t idx : *bucketPtr) {
                if (idx < records.size()) {
                    result.push_back(records[idx]);
                }
            }
        }
        CoreAlgo::sort(result, [](const ProductImageRecord& a, const ProductImageRecord& b) {
            if (a.isPrimary != b.isPrimary) return a.isPrimary > b.isPrimary;
            return a.displayOrder < b.displayOrder;
        });
        return result;
    }

    // Thay thế toàn bộ danh sách ảnh của một sản phẩm trên RAM và dựng lại chỉ mục (O(N), chưa tự ghi đĩa)
    void setImagesForProduct(const std::string& productId, const Vector<ProductImageRecord>& imgs) {
        // Xóa các bản ghi ảnh cũ của sản phẩm trước khi thêm danh sách mới
        CoreAlgo::removeIf(records, [&](const ProductImageRecord& r) {
            return r.productId == productId;
        });
        for (const auto& img : imgs) {
            records.push_back(img);
        }
        rebuildIndex();
    }

    // Lấy đường dẫn ảnh đại diện (ưu tiên isPrimary == 1) của sản phẩm (O(1) tra cứu + O(K) duyệt bucket)
    std::string getImagePath(const std::string& productId) const {
        auto lookupBucket = [&](const std::string& key) -> std::string {
            const Vector<size_t>* bucketPtr = indexByProductId.find(key);
            if (bucketPtr == nullptr || bucketPtr->empty()) return "";
            for (size_t idx : *bucketPtr) {
                if (idx < records.size() && records[idx].isPrimary == 1) {
                    return records[idx].imagePath;
                }
            }
            for (size_t idx : *bucketPtr) {
                if (idx < records.size()) {
                    return records[idx].imagePath;
                }
            }
            return "";
        };

        std::string found = lookupBucket(productId);
        if (!found.empty()) return found;

        // Hỗ trợ tra cứu tương đương giữa "PHN-000101" và "101"
        if (productId.rfind("PHN-", 0) == 0) {
            try {
                int num = std::stoi(productId.substr(4));
                return lookupBucket(std::to_string(num));
            } catch (...) {}
        }
        return "";
    }

    // Gán hoặc cập nhật đường dẫn ảnh chính cho sản phẩm trên RAM (O(1) trung bình, chưa tự ghi đĩa)
    bool setImagePath(const std::string& productId, const std::string& relativePath) {
        const Vector<size_t>* bucketPtr = indexByProductId.find(productId);
        if (bucketPtr != nullptr && !bucketPtr->empty()) {
            size_t idx = bucketPtr->front();
            if (idx < records.size()) {
                records[idx].imagePath = relativePath;
                return true;
            }
        }
        ProductImageRecord rec;
        rec.productId = productId;
        rec.imagePath = relativePath;
        rec.isPrimary = 1;
        rec.displayOrder = 1;
        indexByProductId[productId].push_back(records.size());
        records.push_back(rec);
        return true;
    }

    // Xóa toàn bộ ảnh gắn với productId trên RAM và dựng lại chỉ mục băm (O(N), chưa tự ghi đĩa)
    bool removeImagePath(const std::string& productId) {
        const Vector<size_t>* bucketPtr = indexByProductId.find(productId);
        if (bucketPtr == nullptr || bucketPtr->empty()) {
            return false;
        }
        int removedCount = CoreAlgo::removeIf(records, [&](const ProductImageRecord& r) {
            return r.productId == productId;
        });
        if (removedCount > 0) {
            rebuildIndex();
        }
        return removedCount > 0;
    }

    // Truy xuất toàn bộ danh sách bản ghi ảnh trên RAM (O(1))
    const Vector<ProductImageRecord>& getAll() const { return records; }
};

#endif // PRODUCT_IMAGE_REPOSITORY_H

