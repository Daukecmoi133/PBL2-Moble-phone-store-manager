/*
 * Tệp: DiscountCode.h
 * Vai trò OOP: Lớp thực thể Mã giảm giá / Voucher khuyến mãi — hợp thành với `DateTime`
 *              (`startDate`, `endDate`) và `DiscountType`, đóng gói quy tắc kiểm tra
 *              hiệu lực, điều kiện đơn tối thiểu, quản lý hạn mức lượt dùng và tính chiết khấu
 *              trước thuế VAT thông qua `PricingCalculator`.
 * Định dạng tệp `Discount.txt` (chuẩn 9 cột phân tách bằng '|', tương thích ngược định dạng cũ 3 trường):
 *   code|type|value|startDate|endDate|minOrder|maxDiscount|maxUsage|usedCount
 *   (Quy ước cột type: 0 = PERCENTAGE, 1 = FIXED_AMOUNT)
 */
#ifndef DISCOUNTCODE_H
#define DISCOUNTCODE_H

#include <string>
#include <cmath>
#include <sstream>
#include "Common.h"
#include "../utils/AppClock.h"
#include "../utils/DateTime.h"
#include "../utils/PricingCalculator.h"
#include "../utils/StringHelper.h"
#include "../utils/TextCodec.h"

// Thực thể mã giảm giá áp dụng trên giá trị hàng trước thuế VAT
class DiscountCode {
private:
    std::string code;               // Mã voucher (ví dụ: SALE10, GIAM500K)
    DiscountType type;              // Kiểu giảm giá (PERCENTAGE hoặc FIXED_AMOUNT)
    double value;                   // Giá trị giảm (% hoặc số tiền VNĐ)
    DateTime startDate;             // Thời điểm bắt đầu hiệu lực
    DateTime endDate;               // Thời điểm hết hiệu lực
    double minOrderValue;           // Giá trị đơn hàng tối thiểu để áp dụng
    double maxDiscountValue;        // Mức giảm tối đa (áp dụng cho loại giảm theo %)
    int maxUsage;                   // Tổng số lượt sử dụng tối đa
    int usedCount;                  // Số lượt đã sử dụng

public:
    DiscountCode(); // Hàm dựng mặc định
    DiscountCode(std::string code, DiscountType type, double value,
                 DateTime start, DateTime end, double minOrder = 0.0, 
                 double maxDiscount = 0.0, int maxUsage = 100, int usedCount = 0); // Hàm dựng khởi tạo đầy đủ điều kiện khuyến mãi

    // Các phương thức truy xuất thuộc tính (Getters)
    std::string getCode() const;       // Lấy mã giảm giá
    DiscountType getType() const;      // Lấy kiểu giảm giá
    double getValue() const;           // Lấy giá trị giảm (% hoặc VNĐ)
    DateTime getStartDate() const;     // Lấy thời điểm bắt đầu hiệu lực
    DateTime getEndDate() const;       // Lấy thời điểm hết hiệu lực
    double getMinOrderValue() const;   // Lấy giá trị đơn tối thiểu
    double getMaxDiscountValue() const; // Lấy mức giảm tối đa
    int getMaxUsage() const;           // Lấy giới hạn lượt sử dụng
    int getUsedCount() const;          // Lấy số lượt đã sử dụng

    // Các phương thức cập nhật thuộc tính (Setters)
    void setCode(const std::string& c); // Cập nhật mã giảm giá
    void setUsedCount(int u);           // Cập nhật số lượt đã sử dụng

    // Nghiệp vụ kiểm tra hiệu lực, tính chiết khấu và quản lý lượt dùng
    bool isValid(const DateTime& currentTime = AppClock::now()) const; // Kiểm tra mã còn trong thời hạn và chưa vượt maxUsage
    bool isApplicable(double orderValue, const DateTime& currentTime = AppClock::now()) const; // Kiểm tra mã hợp lệ và đơn hàng đạt minOrderValue
    double calculateDiscount(double orderValue, const DateTime& currentTime = AppClock::now()) const; // Tính số tiền chiết khấu trước VAT qua PricingCalculator
    void increaseUsage(); // Tăng 1 lượt sử dụng khi áp mã thành công (không vượt maxUsage)
    void decreaseUsage(); // Hoàn trả 1 lượt sử dụng khi hủy đơn áp mã (không giảm dưới 0)

    // Tuần tự hóa thành dòng 9 cột lưu tệp Discount.txt
    std::string toFileString() const;

    // Factory Method: đọc dòng từ Discount.txt (hỗ trợ chuẩn 9 cột và định dạng cũ ID TYPE VALUE)
    static DiscountCode fromFileLine(const std::string& line);
};

// ================= CÀI ĐẶT LỚP DISCOUNTCODE =================

inline DiscountCode::DiscountCode() 
    : code(""), type(DiscountType::PERCENTAGE), value(0.0),
      startDate(AppClock::now()), endDate(AppClock::now()), minOrderValue(0.0), maxDiscountValue(0.0),
      maxUsage(100), usedCount(0) {}

inline DiscountCode::DiscountCode(std::string code, DiscountType type, double value,
                                  DateTime start, DateTime end, double minOrder, 
                                  double maxDiscount, int maxUsage, int usedCount)
    : code(code), type(type), value(value), startDate(start), endDate(end),
      minOrderValue(minOrder), maxDiscountValue(maxDiscount),
      maxUsage(maxUsage), usedCount(usedCount) {}

inline std::string DiscountCode::getCode() const { return code; }
inline DiscountType DiscountCode::getType() const { return type; }
inline double DiscountCode::getValue() const { return value; }
inline DateTime DiscountCode::getStartDate() const { return startDate; }
inline DateTime DiscountCode::getEndDate() const { return endDate; }
inline double DiscountCode::getMinOrderValue() const { return minOrderValue; }
inline double DiscountCode::getMaxDiscountValue() const { return maxDiscountValue; }
inline int DiscountCode::getMaxUsage() const { return maxUsage; }
inline int DiscountCode::getUsedCount() const { return usedCount; }

inline void DiscountCode::setCode(const std::string& c) { code = c; }
inline void DiscountCode::setUsedCount(int u) { usedCount = u; }

// Kiểm tra tính hợp lệ của mốc thời gian, hạn dùng và giới hạn lượt sử dụng
inline bool DiscountCode::isValid(const DateTime& currentTime) const {
    if (!startDate.isValid() || !endDate.isValid() || !currentTime.isValid()) return false;
    if (usedCount >= maxUsage) return false;
    if (currentTime < startDate || currentTime > endDate) return false;
    return true;
}

// Kiểm tra mã đủ điều kiện áp dụng cho giá trị đơn hàng hiện tại
inline bool DiscountCode::isApplicable(double orderValue, const DateTime& currentTime) const {
    if (!isValid(currentTime)) return false;
    return orderValue >= minOrderValue;
}

// Tính số tiền giảm trên giá trị đơn trước VAT thông qua PricingCalculator
inline double DiscountCode::calculateDiscount(double orderValue, const DateTime& currentTime) const {
    if (!isApplicable(orderValue, currentTime)) return 0.0;
    return PricingCalculator::computeRawDiscount(orderValue, type, value, maxDiscountValue);
}

// Ghi nhận 1 lượt dùng khi đơn áp mã thành công
inline void DiscountCode::increaseUsage() {
    if (usedCount < maxUsage) {
        ++usedCount;
    }
}

// Hoàn trả 1 lượt dùng khi đơn hàng đã áp mã bị hủy
inline void DiscountCode::decreaseUsage() {
    if (usedCount > 0) {
        --usedCount;
    }
}

// Xuất dòng chuẩn 9 cột cho Discount.txt:
// code|type|value|startDate|endDate|minOrder|maxDiscount|maxUsage|usedCount
inline std::string DiscountCode::toFileString() const {
    std::string valueStr;
    if (type == DiscountType::PERCENTAGE) {
        long long rounded = std::llround(value);
        if (std::fabs(value - static_cast<double>(rounded)) < 1e-9) {
            valueStr = std::to_string(rounded);
        } else {
            std::ostringstream oss;
            oss << value;
            valueStr = oss.str();
        }
    } else {
        valueStr = StringHelper::formatMoneyDisk(value);
    }

    return TextCodec::escapeField(code) + "|" +
           (type == DiscountType::PERCENTAGE ? "0" : "1") + "|" +
           valueStr + "|" +
           startDate.toDateString() + "|" +
           endDate.toDateString() + "|" +
           StringHelper::formatMoneyDisk(minOrderValue) + "|" +
           StringHelper::formatMoneyDisk(maxDiscountValue) + "|" +
           std::to_string(maxUsage) + "|" +
           std::to_string(usedCount);
}

// Factory Method: đọc dòng từ Discount.txt (chuẩn 9 cột phân tách '|', hoặc định dạng cũ phân tách khoảng trắng)
inline DiscountCode DiscountCode::fromFileLine(const std::string& line) {
    if (line.find('|') != std::string::npos) {
        Vector<std::string> parts = TextCodec::splitFields(line, '|');
        if (parts.getSize() < 9) return DiscountCode(); // Dòng thiếu số cột tối thiểu

        std::string code   = StringHelper::trim(TextCodec::unescape(parts[0]));
        int typeInt        = 0;
        double value       = 0.0;
        int maxUsage       = 0;
        int usedCount      = 0;
        try {
            typeInt   = std::stoi(StringHelper::trim(parts[1])); // 0=PERCENTAGE, 1=FIXED_AMOUNT
            value     = (typeInt == 0) ? std::stod(StringHelper::trim(parts[2]))
                                       : StringHelper::parsePrice(parts[2]);
            maxUsage  = std::stoi(StringHelper::trim(parts[7]));
            usedCount = std::stoi(StringHelper::trim(parts[8]));
        } catch (...) {
            return DiscountCode();
        }
        DateTime startDate = DateTime::fromDateString(StringHelper::trim(parts[3]));
        DateTime endDate   = DateTime::fromDateString(StringHelper::trim(parts[4]));
        if (endDate.isValid()) {
            endDate.hour = 23;
            endDate.minute = 59;
            endDate.second = 59;
        }
        double minOrder    = StringHelper::parsePrice(parts[5]);
        double maxDiscount = StringHelper::parsePrice(parts[6]);

        return DiscountCode(code, static_cast<DiscountType>(typeInt), value,
                            startDate, endDate, minOrder, maxDiscount, maxUsage, usedCount);
    } else {
        // Tương thích ngược với định dạng mẫu cũ: ID TYPE VALUE (ví dụ: DIS00001 1 30)
        std::stringstream ss(line);
        std::string code;
        int typeInt = 0;
        double val = 0.0;
        if (ss >> code >> typeInt >> val) {
            DiscountType dt = (typeInt == 2) ? DiscountType::FIXED_AMOUNT : DiscountType::PERCENTAGE;
            return DiscountCode(code, dt, val,
                                DateTime(2026, 1, 1, 0, 0, 0),
                                DateTime(2026, 12, 31, 23, 59, 59),
                                0.0, 5000000.0, 100, 0);
        }
        return DiscountCode();
    }
}

#endif // DISCOUNTCODE_H
