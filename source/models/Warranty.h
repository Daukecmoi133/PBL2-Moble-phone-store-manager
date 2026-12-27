/*
 * Tệp: Warranty.h
 * Vai trò OOP: Lớp thực thể Hồ sơ / Chính sách bảo hành thiết bị (`WAR-...`) — hợp thành
 *              `DateTime` (`startDate`, `endDate`) và `WarrantyPolicyStatus`, liên kết với
 *              `Phone`, `Customer` và `Invoice` qua mã định danh cùng số IMEI thiết bị.
 * Định dạng tệp `Warranties.txt` (9 cột phân tách bằng '|'):
 *   id|phoneId|phoneName|imei|customerId|invoiceId|startDate|endDate|status
 */
#ifndef WARRANTY_H
#define WARRANTY_H

#include <string>
#include <stdexcept>
#include "Common.h"
#include "../core/Vector.h"
#include "../utils/AppClock.h"
#include "../utils/DateTime.h"
#include "../utils/StringHelper.h"
#include "../utils/TextCodec.h"

// Thực thể hồ sơ bảo hành gắn với từng thiết bị (IMEI) và hóa đơn mua hàng
class Warranty {
private:
    std::string id;                  // Mã hồ sơ bảo hành (ví dụ: WAR-000001)
    std::string phoneId;             // Mã điện thoại được bảo hành
    std::string phoneName;           // Tên điện thoại chụp tại thời điểm cấp bảo hành
    std::string imei;                // Số IMEI định danh duy nhất của thiết bị
    std::string customerId;          // Mã khách hàng sở hữu thiết bị
    std::string invoiceId;           // Mã hóa đơn làm căn cứ bảo hành
    DateTime startDate;              // Thời điểm bắt đầu hiệu lực bảo hành
    DateTime endDate;                // Thời điểm kết thúc thời hạn bảo hành
    WarrantyPolicyStatus status;     // Trạng thái hiệu lực của hồ sơ bảo hành

public:
    Warranty(); // Hàm dựng mặc định ở trạng thái ACTIVE
    Warranty(std::string id, std::string phoneId, std::string phoneName,
             std::string imei, std::string customerId, std::string invoiceId,
             DateTime startDate, DateTime endDate, WarrantyPolicyStatus status); // Hàm dựng khởi tạo đầy đủ hồ sơ bảo hành

    // Các phương thức truy xuất thuộc tính (Getters)
    std::string getID() const { return id; }
    std::string getPhoneId() const { return phoneId; }
    std::string getPhoneName() const { return phoneName; }
    std::string getImei() const { return imei; }
    std::string getCustomerId() const { return customerId; }
    std::string getInvoiceId() const { return invoiceId; }
    DateTime getStartDate() const { return startDate; }
    DateTime getEndDate() const { return endDate; }
    WarrantyPolicyStatus getStatus() const { return status; }

    // Cập nhật trạng thái hiệu lực hồ sơ bảo hành
    void setStatus(WarrantyPolicyStatus s) { status = s; }

    // Kiểm tra hồ sơ đã hết hạn theo đồng hồ hệ thống (AppClock) hoặc bị vô hiệu hóa
    bool isExpired() const;

    // Loại bỏ ký tự phân tách '|' và ký tự xuống dòng để tránh phá vỡ cấu trúc dòng tệp
    static std::string sanitizeField(const std::string& input);

    // Tuần tự hóa thành dòng 9 cột lưu tệp Warranties.txt
    std::string toFileString() const;
    // Factory Method: đọc dòng từ Warranties.txt; ném std::runtime_error nếu thiếu 9 cột
    static Warranty fromFileLine(const std::string& line);
};

// ================= CÀI ĐẶT LỚP WARRANTY =================

inline Warranty::Warranty()
    : id(""), phoneId(""), phoneName(""), imei(""), customerId(""),
      invoiceId(""), startDate(), endDate(), status(WarrantyPolicyStatus::ACTIVE) {}

inline Warranty::Warranty(std::string id, std::string phoneId, std::string phoneName,
                         std::string imei, std::string customerId, std::string invoiceId,
                         DateTime startDate, DateTime endDate, WarrantyPolicyStatus status)
    : id(id), phoneId(phoneId), phoneName(phoneName), imei(imei), customerId(customerId),
      invoiceId(invoiceId), startDate(startDate), endDate(endDate), status(status) {}

// Hết hiệu lực nếu trạng thái là EXPIRED/VOIDED hoặc thời điểm hiện tại vượt quá endDate
inline bool Warranty::isExpired() const {
    if (status == WarrantyPolicyStatus::EXPIRED || status == WarrantyPolicyStatus::VOIDED) return true;
    DateTime current = AppClock::now();
    return current > endDate;
}

inline std::string Warranty::sanitizeField(const std::string& input) {
    std::string result;
    result.reserve(input.size());
    for (char c : input) {
        if (c == '|' || c == '\r' || c == '\n') continue;
        result.push_back(c);
    }
    return result;
}

// Xuất dòng chuẩn 9 cột: id|phoneId|phoneName|imei|customerId|invoiceId|startDate|endDate|status
inline std::string Warranty::toFileString() const {
    return TextCodec::escapeField(id) + "|" +
           TextCodec::escapeField(phoneId) + "|" +
           TextCodec::escapeField(phoneName) + "|" +
           TextCodec::escapeField(imei) + "|" +
           TextCodec::escapeField(customerId) + "|" +
           TextCodec::escapeField(invoiceId) + "|" +
           startDate.toString() + "|" +
           endDate.toString() + "|" +
           std::to_string(static_cast<int>(status));
}

// Factory Method: phân tích dòng dữ liệu từ Warranties.txt thành đối tượng Warranty
inline Warranty Warranty::fromFileLine(const std::string& line) {
    Vector<std::string> tokens = TextCodec::splitFields(line, '|');
    if (tokens.getSize() < 9) {
        throw std::runtime_error("Du lieu ho so bao hanh khong du 9 cot!");
    }
    Warranty w;
    w.id = StringHelper::trim(TextCodec::unescape(tokens[0]));
    w.phoneId = StringHelper::trim(TextCodec::unescape(tokens[1]));
    w.phoneName = TextCodec::unescape(tokens[2]);
    w.imei = StringHelper::trim(TextCodec::unescape(tokens[3]));
    w.customerId = StringHelper::trim(TextCodec::unescape(tokens[4]));
    w.invoiceId = StringHelper::trim(TextCodec::unescape(tokens[5]));
    w.startDate = DateTime::fromString(StringHelper::trim(tokens[6]));
    w.endDate = DateTime::fromString(StringHelper::trim(tokens[7]));
    int stCode = std::stoi(StringHelper::trim(tokens[8]));
    w.status = static_cast<WarrantyPolicyStatus>(stCode);
    return w;
}

#endif // WARRANTY_H