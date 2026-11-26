// ĐỐI TƯƠNG MÃ GIẢM GIÁ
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

class DiscountCode {
private:
    std::string code;               // Mã voucher (ví dụ: SALE10, GIAM500K)
    DiscountType type;              // PERCENTAGE hoặc FIXED_AMOUNT
    double value;                   // Giá trị (% hoặc số tiền)
    DateTime startDate;             // Ngày bắt đầu hiệu lực
    DateTime endDate;               // Ngày hết hạn
    double minOrderValue;           // Giá trị đơn hàng tối thiểu để áp dụng
    double maxDiscountValue;        // Mức giảm giá tối đa (dành cho loại %)
    int maxUsage;                   // Lượt sử dụng tối đa
    int usedCount;                  // Số lượt đã dùng

public:
    DiscountCode(); // Tạo mã giảm giá với giá trị và số lượt dùng mặc định
    DiscountCode(std::string code, DiscountType type, double value,
                 DateTime start, DateTime end, double minOrder = 0.0, 
                 double maxDiscount = 0.0, int maxUsage = 100, int usedCount = 0); // Tạo mã giảm giá cùng điều kiện áp dụng

    std::string getCode() const; // Lấy mã giảm giá
    DiscountType getType() const; // Lấy kiểu giảm theo phần trăm hoặc số tiền
    double getValue() const; // Lấy giá trị giảm
    DateTime getStartDate() const; // Lấy thời điểm bắt đầu hiệu lực
    DateTime getEndDate() const; // Lấy thời điểm hết hiệu lực
    double getMinOrderValue() const; // Lấy giá trị đơn hàng tối thiểu
    double getMaxDiscountValue() const; // Lấy mức giảm tối đa
    int getMaxUsage() const; // Lấy giới hạn số lượt sử dụng
    int getUsedCount() const; // Lấy số lượt đã sử dụng

    void setCode(const std::string& c); // Cập nhật mã giảm giá
    void setUsedCount(int u); // Cập nhật số lượt đã sử dụng

    bool isValid(const DateTime& currentTime = AppClock::now()) const; // Kiểm tra mã còn hạn và chưa hết lượt dùng
    bool isApplicable(double orderValue, const DateTime& currentTime = AppClock::now()) const; // Kiểm tra mã có áp dụng được cho giá trị đơn hàng
    double calculateDiscount(double orderValue, const DateTime& currentTime = AppClock::now()) const; // Tính số tiền giảm nếu mã áp dụng được
    void increaseUsage(); // Ghi nhận một lượt sử dụng thành công
    void decreaseUsage(); // Hoàn lại một lượt sử dụng, không giảm dưới 0

    // Ghi thành 1 dòng chuẩn Discount.txt
    std::string toFileString() const;

    // Đọc và phân tích một dòng từ Discount.txt
    // Format: code|type|value|startDate|endDate|minOrder|maxDiscount|maxUsage|usedCount
    static DiscountCode fromFileLine(const std::string& line);
};

// ================= IMPLEMENTATION =================

// Hàm dựng mặc định
inline DiscountCode::DiscountCode() 
    : code(""), type(DiscountType::PERCENTAGE), value(0.0),
      startDate(AppClock::now()), endDate(AppClock::now()), minOrderValue(0.0), maxDiscountValue(0.0),
      maxUsage(100), usedCount(0) {}

//Hàm dựng đủ tham số
inline DiscountCode::DiscountCode(std::string code, DiscountType type, double value,
                                  DateTime start, DateTime end, double minOrder, 
                                  double maxDiscount, int maxUsage, int usedCount)
    : code(code), type(type), value(value), startDate(start), endDate(end),
      minOrderValue(minOrder), maxDiscountValue(maxDiscount),
      maxUsage(maxUsage), usedCount(usedCount) {}

// Hàm getter tất cả thuộc tính của DiscountCode
inline std::string DiscountCode::getCode() const { return code; }                       // getter mã code
inline DiscountType DiscountCode::getType() const { return type; }                      // getter phương thức giảm giá
inline double DiscountCode::getValue() const { return value; }                          // getter giá trị được giảm tùy theo phương thức
inline DateTime DiscountCode::getStartDate() const { return startDate; }                // getter thời điểm mã có hiệu lực
inline DateTime DiscountCode::getEndDate() const { return endDate; }                    // getter thời điểm mã hết hiệu lực
inline double DiscountCode::getMinOrderValue() const { return minOrderValue; }          // getter giá trị đơn hàng nhỏ nhất mã có hiệu lực
inline double DiscountCode::getMaxDiscountValue() const { return maxDiscountValue; }    // getter giá trị mã giảm tối đa
inline int DiscountCode::getMaxUsage() const { return maxUsage; }                       // getter số lượng mã được phép sử dụng
inline int DiscountCode::getUsedCount() const { return usedCount; }                     // getter số lượng mã đã được sử dụng

// setter các thuộc tính
inline void DiscountCode::setCode(const std::string& c) { code = c; }                   // setter mã code           
inline void DiscountCode::setUsedCount(int u) { usedCount = u; }  
                      // setter số lượng mã được phép sử dụng
// Hàm xác minh mã còn hạn không
inline bool DiscountCode::isValid(const DateTime& currentTime) const {
    if (!startDate.isValid() || !endDate.isValid() || !currentTime.isValid()) return false;
    if (usedCount >= maxUsage) return false;
    if (currentTime < startDate || currentTime > endDate) return false;
    return true;
}
// Hàm xác minh mã hợp lệ không
inline bool DiscountCode::isApplicable(double orderValue, const DateTime& currentTime) const {
    if (!isValid(currentTime)) return false;
    return orderValue >= minOrderValue;
}
// Hàm tính giá trị mã có thể giảm (tính trên giá trị trước VAT qua PricingCalculator)
inline double DiscountCode::calculateDiscount(double orderValue, const DateTime& currentTime) const {
    if (!isApplicable(orderValue, currentTime)) return 0.0;
    return PricingCalculator::computeRawDiscount(orderValue, type, value, maxDiscountValue);
}
// Hàm tăng số lượng sử dụng khi mã được dùng thành công
inline void DiscountCode::increaseUsage() {
    if (usedCount < maxUsage) {
        ++usedCount;
    }
}
// Hàm hoàn trả lượt sử dụng khi đơn hàng áp mã bị hủy (D4)
inline void DiscountCode::decreaseUsage() {
    if (usedCount > 0) {
        --usedCount;
    }
}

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

// Phân tích dòng dữ liệu từ Discount.txt thành đối tượng DiscountCode
// Format chuẩn: code|type|value|startDate|endDate|minOrder|maxDiscount|maxUsage|usedCount
// Hỗ trợ định dạng cũ: ID TYPE VALUE (ví dụ: DIS00001 1 30)
inline DiscountCode DiscountCode::fromFileLine(const std::string& line) {
    if (line.find('|') != std::string::npos) {
        Vector<std::string> parts = TextCodec::splitFields(line, '|');
        if (parts.getSize() < 9) return DiscountCode(); // Dòng không hợp lệ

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
