/**
 * @file ProductMarketingRepository.h
 * @brief Tầng truy xuất dữ liệu thông tin thương mại/khuyến mãi sản phẩm (ProductMarketingRecord).
 *
 * - Tệp dữ liệu quản lý: `data/Device/ProductMarketing.txt` (9 cột theo `SchemaHelper::PRODUCT_MARKETING_HEADER`:
 *   giá niêm yết, thời gian khuyến mãi, trả góp, danh sách màu sắc, bảo hành và đổi trả).
 * - Cấu trúc lưu trên RAM: `Vector<ProductMarketingRecord>` kết hợp chỉ mục băm
 *   `HashTable<std::string, size_t>` ánh xạ `productId -> chỉ số phần tử` để tra cứu O(1) trung bình.
 * - Cơ chế toàn vẹn dữ liệu: Ghi nguyên tử (Atomic Write qua `FileHelper::atomicWrite`) khi gọi
 *   `saveToFile()`; các thao tác cập nhật/xóa thực hiện trên RAM và caller chủ động gọi `saveToFile()`;
 *   lọc UTF-8 BOM và kiểm tra header qua `SchemaHelper::inspectFirstLine`.
 */
#ifndef PRODUCT_MARKETING_REPOSITORY_H
#define PRODUCT_MARKETING_REPOSITORY_H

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
 * @struct ProductMarketingRecord
 * @brief Bản ghi thông tin giá niêm yết, khuyến mãi, trả góp, màu sắc và chính sách của sản phẩm.
 */
struct ProductMarketingRecord {
    std::string productId;          // Mã sản phẩm liên kết (ví dụ: PHN-000101)
    double listPrice = 0.0;         // Giá niêm yết gốc trước khuyến mãi
    std::string saleStart;          // Thời điểm bắt đầu khuyến mãi
    std::string saleEnd;            // Thời điểm kết thúc khuyến mãi
    bool installmentEnabled = false;// Cờ hỗ trợ mua trả góp (true/false)
    std::string installmentNote;    // Ghi chú điều kiện trả góp
    Vector<std::string> colors;     // Danh sách phiên bản màu sắc (phân tách ',' khi lưu tệp)
    int warrantyMonths = 12;        // Thời hạn bảo hành mặc định (tháng)
    int returnDays = 30;            // Số ngày hỗ trợ đổi trả mặc định

    // Tuần tự hóa bản ghi thành dòng 9 cột phân tách '|' (escape trường và trường con qua TextCodec)
    std::string toFileLine() const {
        std::ostringstream ss;
        std::string colorStr;
        for (size_t i = 0; i < colors.size(); ++i) {
            if (i > 0) colorStr += ",";
            colorStr += TextCodec::escapeSubField(colors[i]);
        }
        ss << TextCodec::escapeField(productId) << "|"
           << StringHelper::formatMoneyDisk(listPrice) << "|"
           << TextCodec::escapeField(saleStart) << "|"
           << TextCodec::escapeField(saleEnd) << "|"
           << (installmentEnabled ? "1" : "0") << "|"
           << TextCodec::escapeField(installmentNote) << "|"
           << colorStr << "|"
           << warrantyMonths << "|"
           << returnDays;
        return ss.str();
    }

    // Giải tuần tự một dòng văn bản thành ProductMarketingRecord; dùng giá trị mặc định nếu cột số lỗi
    static bool fromFileLine(const std::string& line, ProductMarketingRecord& out) {
        if (line.empty() || line[0] == '#') return false;
        auto tokens = TextCodec::splitFields(line, '|');
        if (tokens.getSize() < 9) return false;

        out.productId = StringHelper::trim(TextCodec::unescape(tokens[0]));
        if (out.productId == "productId" || out.productId.empty()) return false;

        out.listPrice = StringHelper::parsePrice(tokens[1]);
        out.saleStart = StringHelper::trim(TextCodec::unescape(tokens[2]));
        out.saleEnd = StringHelper::trim(TextCodec::unescape(tokens[3]));
        out.installmentEnabled = (StringHelper::trim(tokens[4]) == "1");
        out.installmentNote = TextCodec::unescape(tokens[5]);

        out.colors.clear();
        const std::string& rawColors = tokens[6];
        if (!rawColors.empty()) {
            auto cTokens = TextCodec::splitFields(rawColors, ',');
            for (int i = 0; i < cTokens.getSize(); ++i) {
                std::string tc = TextCodec::unescape(cTokens[i]);
                if (!tc.empty()) out.colors.push_back(tc);
            }
        }

        try {
            out.warrantyMonths = std::stoi(StringHelper::trim(tokens[7]));
        } catch (...) {
            out.warrantyMonths = 12;
        }

        try {
            out.returnDays = std::stoi(StringHelper::trim(tokens[8]));
        } catch (...) {
            out.returnDays = 30;
        }

        return true;
    }
};

/**
 * @class ProductMarketingRepository
 * @brief Quản lý nạp, lưu và tra cứu thông tin thương mại sản phẩm theo `productId`.
 *
 * Tra cứu và cập nhật theo `productId` đạt O(1) trung bình nhờ `HashTable`;
 * thao tác xóa gọi `rebuildIndex()` có độ phức tạp O(N) để đồng bộ lại chỉ số.
 */
class ProductMarketingRepository {
private:
    std::string filePath;                            // Đường dẫn tệp ProductMarketing.txt
    Vector<ProductMarketingRecord> records;          // Danh sách bản ghi marketing trên RAM
    HashTable<std::string, size_t> indexByProductId; // Chỉ mục băm ánh xạ productId -> vị trí trong records

    // Dựng lại toàn bộ chỉ mục băm sau khi xóa phần tử khỏi Vector (O(N))
    void rebuildIndex() {
        indexByProductId.clear();
        for (size_t i = 0; i < records.size(); ++i) {
            indexByProductId[records[i].productId] = i;
        }
    }

public:
    // Khởi tạo Repository với đường dẫn tệp mặc định
    ProductMarketingRepository(std::string path = "data/Device/ProductMarketing.txt")
        : filePath(path) {}

    const std::string& getFilePath() const { return filePath; }
    std::string getResolvedFilePath() const { return PathHelper::resolveDataPath(filePath); }
    const Vector<ProductMarketingRecord>& getAll() const { return records; }

    // Nạp dữ liệu từ tệp vào RAM và xây chỉ mục HashTable (O(N) trung bình);
    // xử lý UTF-8 BOM, CRLF, kiểm tra header qua SchemaHelper; trùng productId sẽ ghi đè bản mới hơn
    bool loadFromFile() {
        records.clear();
        indexByProductId.clear();
        std::string resolved = PathHelper::resolveDataPath(filePath);
        std::ifstream file(resolved);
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
                    SchemaHelper::PRODUCT_MARKETING_HEADER,
                    {},
                    resolved,
                    [](const std::string& l) {
                        return SchemaHelper::looksLikePrefixedRecord(l, "PHN");
                    });
                if (kind != SchemaHelper::FirstLineKind::DATA_ROW) {
                    continue;
                }
            }

            ProductMarketingRecord rec;
            if (ProductMarketingRecord::fromFileLine(line, rec)) {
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

    // Ghi toàn bộ bản ghi marketing xuống tệp qua cơ chế Atomic Write (O(N))
    bool saveToFile() const {
        std::string resolved = PathHelper::resolveDataPath(filePath);
        return FileHelper::atomicWrite(resolved, [&](std::ofstream& out) {
            out << SchemaHelper::PRODUCT_MARKETING_HEADER << "\n";
            for (const auto& r : records) {
                out << r.toFileLine() << "\n";
            }
            return out.good();
        });
    }

    // Tra cứu con trỏ chỉ đọc theo productId qua HashTable (O(1) trung bình)
    const ProductMarketingRecord* findByProductId(const std::string& productId) const {
        const size_t* idxPtr = indexByProductId.find(productId);
        if (idxPtr != nullptr && *idxPtr < records.size()) {
            return &records[*idxPtr];
        }
        return nullptr;
    }

    // Lấy bản ghi theo productId; trả về bản ghi mặc định (bảo hành 12 tháng, đổi trả 30 ngày) nếu chưa có (O(1) trung bình)
    ProductMarketingRecord getByProductId(const std::string& productId) const {
        const size_t* idxPtr = indexByProductId.find(productId);
        if (idxPtr != nullptr && *idxPtr < records.size()) {
            return records[*idxPtr];
        }
        ProductMarketingRecord def;
        def.productId = productId;
        return def;
    }

    // Thêm mới hoặc cập nhật bản ghi theo productId trên RAM (O(1) trung bình, chưa tự ghi đĩa)
    void setByProductId(const ProductMarketingRecord& record) {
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

#endif // PRODUCT_MARKETING_REPOSITORY_H
