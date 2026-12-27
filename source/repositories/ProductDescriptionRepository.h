/**
 * @file ProductDescriptionRepository.h
 * @brief Tầng truy xuất dữ liệu mô tả và điểm nổi bật sản phẩm (ProductDescriptionRecord).
 *
 * - Tệp dữ liệu quản lý: `data/Device/ProductDescriptions.txt` (3 cột `productId|shortHighlights|description`
 *   theo `SchemaHelper::PRODUCT_DESCRIPTIONS_HEADER`).
 * - Cấu trúc lưu trên RAM: `Vector<ProductDescriptionRecord>` kết hợp chỉ mục băm
 *   `HashTable<std::string, size_t>` ánh xạ `productId -> chỉ số phần tử` để tra cứu O(1) trung bình.
 * - Cơ chế toàn vẹn dữ liệu: Ghi nguyên tử (Atomic Write qua `FileHelper::atomicWrite`) khi gọi
 *   `saveToFile()`; các hàm `setByProductId` / `removeByProductId` chỉ cập nhật RAM (caller chủ động
 *   gọi `saveToFile()` và quản lý rollback ở tầng Service nếu cần); lọc UTF-8 BOM và kiểm tra header
 *   qua `SchemaHelper::inspectFirstLine`.
 */
#ifndef PRODUCT_DESCRIPTION_REPOSITORY_H
#define PRODUCT_DESCRIPTION_REPOSITORY_H

#include "../core/HashTable.h"
#include "../core/Vector.h"
#include "../utils/FileHelper.h"
#include "../utils/PathHelper.h"
#include "../utils/StringHelper.h"
#include "../utils/TextCodec.h"
#include "../utils/SchemaHelper.h"
#include <fstream>
#include <sstream>
#include <string>

/**
 * @struct ProductDescriptionRecord
 * @brief Bản ghi mô tả chi tiết và điểm nổi bật của một sản phẩm.
 */
struct ProductDescriptionRecord {
    std::string productId;       // Mã sản phẩm liên kết (ví dụ: PHN-000101)
    std::string shortHighlights; // Tóm tắt các điểm nổi bật ngắn gọn
    std::string description;     // Mô tả chi tiết sản phẩm (có thể chứa ký tự xuống dòng)

    // Mã hóa ký tự xuống dòng '\n' thành chuỗi "\n" (bỏ '\r') phục vụ tuần tự hóa một dòng
    static std::string encodeNewlines(const std::string& input) {
        std::string out;
        for (char c : input) {
            if (c == '\n') out += "\\n";
            else if (c == '\r') continue;
            else out += c;
        }
        return out;
    }

    // Giải mã chuỗi "\n" về ký tự xuống dòng '\n' thực tế
    static std::string decodeNewlines(const std::string& input) {
        std::string out;
        for (size_t i = 0; i < input.size(); ++i) {
            if (input[i] == '\\' && i + 1 < input.size() && input[i + 1] == 'n') {
                out += '\n';
                ++i;
            } else {
                out += input[i];
            }
        }
        return out;
    }

    // Tuần tự hóa bản ghi thành một dòng phân tách '|' (có escape qua TextCodec)
    std::string toFileLine() const {
        return TextCodec::escapeField(productId) + "|" +
               TextCodec::escapeField(shortHighlights) + "|" +
               TextCodec::escapeField(description);
    }

    // Giải tuần tự một dòng văn bản thành ProductDescriptionRecord; bỏ qua dòng comment '#' hoặc tiêu đề
    static bool fromFileLine(const std::string& line, ProductDescriptionRecord& out) {
        if (line.empty() || line[0] == '#') return false;
        auto tokens = TextCodec::splitFields(line, '|');
        if (tokens.getSize() < 3) return false;

        out.productId = StringHelper::trim(TextCodec::unescape(tokens[0]));
        if (out.productId == "productId" || out.productId.empty()) return false;

        out.shortHighlights = TextCodec::unescape(tokens[1]);
        out.description = TextCodec::unescape(tokens[2]);
        return true;
    }
};

/**
 * @class ProductDescriptionRepository
 * @brief Quản lý nạp, lưu và tra cứu mô tả sản phẩm theo `productId` bằng chỉ mục HashTable.
 *
 * Tra cứu và cập nhật theo `productId` đạt O(1) trung bình nhờ `indexByProductId`;
 * thao tác xóa gọi `rebuildIndex()` có độ phức tạp O(N) để đồng bộ lại chỉ số sau khi dịch phần tử.
 */
class ProductDescriptionRepository {
private:
    std::string filePath;                            // Đường dẫn tệp ProductDescriptions.txt (chưa/đã tương đối)
    Vector<ProductDescriptionRecord> records;        // Danh sách bản ghi mô tả trên RAM
    HashTable<std::string, size_t> indexByProductId; // Chỉ mục băm ánh xạ productId -> vị trí trong records

    // Xây dựng lại toàn bộ chỉ mục băm sau thao tác xóa phần tử khỏi Vector (O(N))
    void rebuildIndex() {
        indexByProductId.clear();
        for (size_t i = 0; i < records.size(); ++i) {
            indexByProductId[records[i].productId] = i;
        }
    }

public:
    // Khởi tạo Repository với đường dẫn tệp mặc định
    ProductDescriptionRepository(std::string path = "data/Device/ProductDescriptions.txt")
        : filePath(path) {}

    const std::string& getFilePath() const { return filePath; }
    std::string getResolvedFilePath() const { return PathHelper::resolveDataPath(filePath); }
    const Vector<ProductDescriptionRecord>& getAll() const { return records; }

    // Nạp dữ liệu từ tệp vào RAM và xây chỉ mục HashTable (O(N) trung bình);
    // xử lý UTF-8 BOM, CRLF, kiểm tra header qua SchemaHelper; trùng productId sẽ ghi đè bản mới hơn
    bool loadFromFile() {
        records.clear();
        indexByProductId.clear();
        std::string resolved = PathHelper::resolveDataPath(filePath);
        std::ifstream file(resolved);
        if (!file.is_open()) return false;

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
                    SchemaHelper::PRODUCT_DESCRIPTIONS_HEADER,
                    {},
                    resolved,
                    [](const std::string& l) {
                        return SchemaHelper::looksLikePrefixedRecord(l, "PHN");
                    });
                if (kind != SchemaHelper::FirstLineKind::DATA_ROW) {
                    continue;
                }
            }

            ProductDescriptionRecord rec;
            if (ProductDescriptionRecord::fromFileLine(line, rec)) {
                const size_t* idxPtr = indexByProductId.find(rec.productId);
                if (idxPtr != nullptr && *idxPtr < records.size()) {
                    records[*idxPtr] = rec;
                } else {
                    indexByProductId[rec.productId] = records.size();
                    records.push_back(rec);
                }
            }
        }
        return true;
    }

    // Ghi toàn bộ danh sách mô tả xuống tệp qua cơ chế Atomic Write (O(N))
    bool saveToFile() const {
        std::string resolved = PathHelper::resolveDataPath(filePath);
        return FileHelper::atomicWrite(resolved, [&](std::ofstream& out) {
            out << SchemaHelper::PRODUCT_DESCRIPTIONS_HEADER << "\n";
            for (const auto& r : records) {
                out << r.toFileLine() << "\n";
            }
            return out.good();
        });
    }

    // Tra cứu con trỏ chỉ đọc tới bản ghi theo productId qua HashTable (O(1) trung bình)
    const ProductDescriptionRecord* findByProductId(const std::string& productId) const {
        const size_t* idxPtr = indexByProductId.find(productId);
        if (idxPtr != nullptr && *idxPtr < records.size()) {
            return &records[*idxPtr];
        }
        return nullptr;
    }

    // Lấy bản ghi theo productId; trả về bản ghi mặc định rỗng nếu chưa có (O(1) trung bình)
    ProductDescriptionRecord getByProductId(const std::string& productId) const {
        const size_t* idxPtr = indexByProductId.find(productId);
        if (idxPtr != nullptr && *idxPtr < records.size()) {
            return records[*idxPtr];
        }
        ProductDescriptionRecord def;
        def.productId = productId;
        return def;
    }

    // Thêm mới hoặc cập nhật bản ghi theo productId trên RAM (O(1) trung bình, chưa tự ghi đĩa)
    void setByProductId(const ProductDescriptionRecord& record) {
        const size_t* idxPtr = indexByProductId.find(record.productId);
        if (idxPtr != nullptr && *idxPtr < records.size()) {
            records[*idxPtr] = record;
            return;
        }
        indexByProductId[record.productId] = records.size();
        records.push_back(record);
    }

    // Xóa bản ghi theo productId trên RAM và dựng lại chỉ mục băm (O(N), chưa tự ghi đĩa)
    void removeByProductId(const std::string& productId) {
        const size_t* idxPtr = indexByProductId.find(productId);
        if (idxPtr == nullptr || *idxPtr >= records.size()) {
            return;
        }
        records.removeAt(static_cast<int>(*idxPtr));
        rebuildIndex();
    }
};

#endif // PRODUCT_DESCRIPTION_REPOSITORY_H
