/**
 * @file StoreSettingsRepository.h
 * @brief Tầng truy xuất cấu hình hệ thống cửa hàng dạng cặp khóa-giá trị (Key-Value).
 *
 * - Tệp dữ liệu quản lý: `data/system/StoreSettings.txt` (2 cột `key|value` theo
 *   `SchemaHelper::STORE_SETTINGS_HEADER`).
 * - Cấu trúc lưu trên RAM: Cây cân bằng `AVL<std::string, std::string>` đảm bảo độ phức tạp
 *   tra cứu, thêm và cập nhật O(log N) trong mọi trường hợp, đồng thời xuất tệp theo thứ tự
 *   từ điển tăng dần của khóa qua duyệt trung tự (`forEachInOrder`).
 * - Cơ chế toàn vẹn dữ liệu: Ghi nguyên tử (Atomic Write qua `FileHelper::atomicWrite`) khi
 *   gọi `saveToFile()`; các hàm `set` / `setVatRate` chỉ cập nhật RAM (caller chủ động gọi
 *   `saveToFile()`); lọc UTF-8 BOM, bỏ qua dòng chú thích `#` và kiểm tra header qua
 *   `SchemaHelper::inspectFirstLine`; tự động bổ sung giá trị mặc định cho các khóa thiết yếu.
 */
#ifndef STORE_SETTINGS_REPOSITORY_H
#define STORE_SETTINGS_REPOSITORY_H

#include "../core/AVL.h"
#include "../utils/FileHelper.h"
#include "../utils/PathHelper.h"
#include "../utils/PricingCalculator.h"
#include "../utils/StringHelper.h"
#include "../utils/TextCodec.h"
#include "../utils/SchemaHelper.h"
#include <fstream>
#include <string>

/**
 * @class StoreSettingsRepository
 * @brief Quản lý nạp, lưu và truy xuất cấu hình chính sách cửa hàng và thuế suất VAT bằng cây AVL.
 */
class StoreSettingsRepository {
private:
    std::string filePath;                    // Đường dẫn tệp StoreSettings.txt
    AVL<std::string, std::string> settings;  // Cây AVL lưu cặp key -> value trên RAM (tra cứu O(log N))

    // Bổ sung các cấu hình mặc định (vận chuyển, đổi trả, bảo hành, VAT) nếu chưa có trong cây AVL (O(log N))
    void initDefaults() {
        if (!settings.contains("store_shipping_policy")) {
            settings["store_shipping_policy"] = "Miễn phí vận chuyển hỏa tốc toàn quốc & Cho phép đồng kiểm trước khi nhận hàng";
        }
        if (!settings.contains("store_return_policy")) {
            settings["store_return_policy"] = "1 đổi 1 trong vòng 30 ngày nếu có lỗi từ nhà sản xuất";
        }
        if (!settings.contains("store_warranty_policy")) {
            settings["store_warranty_policy"] = "Bảo hành chính hãng 12 tháng tại các trung tâm bảo hành ủy quyền trên toàn quốc";
        }
        if (!settings.contains("vat_rate")) {
            settings["vat_rate"] = PricingCalculator::formatVatRateDisk(PricingCalculator::DEFAULT_VAT_RATE);
        }
    }

public:
    // Khởi tạo Repository và nạp sẵn các giá trị cấu hình mặc định vào cây AVL
    StoreSettingsRepository(std::string path = "data/system/StoreSettings.txt")
        : filePath(path) {
        initDefaults();
    }

    const std::string& getFilePath() const { return filePath; }
    std::string getResolvedFilePath() const { return PathHelper::resolveDataPath(filePath); }
    const AVL<std::string, std::string>& getAll() const { return settings; }
    // Kiểm tra sự tồn tại của khóa cấu hình trong cây AVL (O(log N))
    bool hasKey(const std::string& key) const { return settings.contains(key); }

    // Nạp cấu hình từ tệp vào cây AVL (O(N log N));
    // xử lý UTF-8 BOM, CRLF, kiểm tra header qua SchemaHelper và bổ sung khóa mặc định nếu thiếu
    bool loadFromFile() {
        std::string resolved = PathHelper::resolveDataPath(filePath);
        std::ifstream file(resolved);
        if (!file.is_open()) {
            initDefaults();
            return false;
        }

        settings.clear();
        std::string line;
        bool isFirstNonEmpty = true;
        int lineNum = 0;
        while (std::getline(file, line)) {
            ++lineNum;
            if (lineNum == 1) StringHelper::stripUtf8Bom(line);
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (StringHelper::trim(line).empty() || line[0] == '#') continue;

            if (isFirstNonEmpty) {
                isFirstNonEmpty = false;
                auto kind = SchemaHelper::inspectFirstLine(
                    line,
                    SchemaHelper::STORE_SETTINGS_HEADER,
                    {},
                    resolved,
                    [](const std::string& l) {
                        Vector<std::string> p = TextCodec::splitFields(l, '|');
                        if (p.getSize() != 2) return false;
                        std::string k = StringHelper::trim(p[0]);
                        return !k.empty() && k != "key" && k.find(' ') == std::string::npos;
                    });
                if (kind != SchemaHelper::FirstLineKind::DATA_ROW) {
                    continue;
                }
            }

            Vector<std::string> parts = TextCodec::splitFields(line, '|');
            if (parts.getSize() >= 2) {
                std::string k = StringHelper::trim(TextCodec::unescape(parts[0]));
                std::string v = TextCodec::unescape(parts[1]);
                if (k != "key" && !k.empty()) {
                    settings[k] = v;
                }
            }
        }
        initDefaults();
        return true;
    }

    // Ghi toàn bộ cấu hình từ cây AVL xuống tệp theo thứ tự khóa tăng dần qua Atomic Write (O(N))
    bool saveToFile() const {
        std::string resolved = PathHelper::resolveDataPath(filePath);
        return FileHelper::atomicWrite(resolved, [&](std::ofstream& out) {
            out << SchemaHelper::STORE_SETTINGS_HEADER << "\n";
            settings.forEachInOrder([&](const std::string& k, const std::string& v) {
                out << TextCodec::escapeField(k) << "|"
                    << TextCodec::escapeField(v) << "\n";
            });
            return out.good();
        });
    }

    // Tra cứu giá trị theo khóa trong cây AVL; trả về defaultValue nếu không tìm thấy (O(log N))
    std::string get(const std::string& key, const std::string& defaultValue = "") const {
        const std::string* valPtr = settings.search(key);
        if (valPtr != nullptr) return *valPtr;
        return defaultValue;
    }

    // Thêm hoặc cập nhật giá trị cho khóa trên cây AVL (O(log N), chưa tự ghi đĩa)
    void set(const std::string& key, const std::string& value) {
        settings[key] = value;
    }

    // Đọc thuế suất VAT (khoảng [0.0, 1.0]) từ cây AVL; trả về DEFAULT_VAT_RATE nếu thiếu hoặc lỗi định dạng (O(log N))
    double getVatRate() const {
        const std::string* valPtr = settings.search("vat_rate");
        if (valPtr != nullptr) {
            double parsed = PricingCalculator::DEFAULT_VAT_RATE;
            if (PricingCalculator::tryParseVatRate(*valPtr, parsed)) {
                return parsed;
            }
        }
        return PricingCalculator::DEFAULT_VAT_RATE;
    }

    // Cập nhật thuế suất VAT trên RAM sau khi kiểm tra hợp lệ trong [0.0, 1.0] (O(log N), chưa tự ghi đĩa)
    bool setVatRate(double rate) {
        if (std::isnan(rate) || std::isinf(rate) || rate < 0.0 || rate > 1.0) {
            return false;
        }
        settings["vat_rate"] = PricingCalculator::formatVatRateDisk(rate);
        return true;
    }
};

#endif // STORE_SETTINGS_REPOSITORY_H

