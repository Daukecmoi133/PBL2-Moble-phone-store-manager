/*
 * Tệp: WarrantyRequest.h
 * Vai trò OOP: Lớp thực thể Phiếu yêu cầu bảo hành (`WREQ-ddmmyyyy-xxxxxx`) — hợp thành
 *              `DateTime` (`createdAt`, `updatedAt`) và `WarrantyStatus`, liên kết với
 *              `Order`, `Phone` và `Customer` qua mã định danh. Cung cấp hàm tiện ích
 *              `sanitizeText` xử lý an toàn ký tự phân tách và cắt độ dài theo ranh giới
 *              ký tự UTF-8 nhiều byte (không làm vỡ dấu tiếng Việt).
 * Định dạng tệp `WarrantyRequests.txt` (chặt chẽ 11 cột phân tách bằng '|'):
 *   id|orderId|phoneId|phoneName|customerId|createdAt|status|issueDescription|technicianNote|resolution|updatedAt
 */
#ifndef WARRANTYREQUEST_H
#define WARRANTYREQUEST_H

#include <string>
#include "Common.h"
#include "../utils/AppClock.h"
#include "../utils/DateTime.h"
#include "../utils/StringHelper.h"
#include "../utils/TextCodec.h"
#include "../utils/IdGenerator.h"
#include "../core/Vector.h"

// Thực thể phiếu tiếp nhận và theo dõi xử lý yêu cầu bảo hành
class WarrantyRequest {
private:
    std::string id;                  // Mã phiếu yêu cầu bảo hành (chuẩn WREQ-ddmmyyyy-xxxxxx)
    std::string orderId;             // Mã đơn hàng liên quan
    std::string phoneId;             // Mã điện thoại cần bảo hành
    std::string phoneName;           // Tên điện thoại chụp tại thời điểm tiếp nhận
    std::string customerId;          // Mã khách hàng gửi yêu cầu
    DateTime createdAt;              // Thời điểm tạo phiếu tiếp nhận
    WarrantyStatus status;           // Trạng thái xử lý yêu cầu (0..3)
    std::string issueDescription;    // Mô tả lỗi hoặc sự cố khách hàng phản ánh
    std::string technicianNote;      // Ghi chú kiểm tra của kỹ thuật viên
    std::string resolution;          // Kết quả xử lý / phương án giải quyết
    DateTime updatedAt;              // Thời điểm cập nhật trạng thái gần nhất

public:
    WarrantyRequest(); // Hàm dựng mặc định ở trạng thái RECEIVED
    WarrantyRequest(const std::string& id,
                    const std::string& orderId,
                    const std::string& phoneId,
                    const std::string& phoneName,
                    const std::string& customerId,
                    const DateTime& createdAt,
                    WarrantyStatus status,
                    const std::string& issueDescription,
                    const std::string& technicianNote = "",
                    const std::string& resolution = "",
                    const DateTime& updatedAt = AppClock::now()); // Hàm dựng khởi tạo đầy đủ phiếu yêu cầu bảo hành

    // Các phương thức truy xuất thuộc tính (Getters)
    std::string getId() const;               // Lấy mã phiếu
    std::string getID() const;               // Lấy mã phiếu (bí danh đồng bộ quy ước getID() với các model khác)
    std::string getOrderId() const;          // Lấy mã đơn hàng liên quan
    std::string getPhoneId() const;          // Lấy mã điện thoại cần bảo hành
    std::string getPhoneName() const;        // Lấy tên điện thoại
    std::string getCustomerId() const;       // Lấy mã khách hàng
    DateTime getCreatedAt() const;           // Lấy thời điểm tiếp nhận
    WarrantyStatus getStatus() const;        // Lấy trạng thái xử lý hiện tại
    std::string getIssueDescription() const; // Lấy mô tả lỗi bảo hành
    std::string getTechnicianNote() const;   // Lấy ghi chú kỹ thuật viên
    std::string getResolution() const;       // Lấy kết quả xử lý
    DateTime getUpdatedAt() const;           // Lấy thời điểm cập nhật gần nhất

    // Các phương thức cập nhật thuộc tính (Setters)
    void setId(const std::string& val);               // Cập nhật mã phiếu
    void setID(const std::string& val);               // Cập nhật mã phiếu (bí danh đồng bộ setID())
    void setOrderId(const std::string& val);          // Cập nhật mã đơn hàng liên quan
    void setPhoneId(const std::string& val);          // Cập nhật mã điện thoại
    void setPhoneName(const std::string& val);        // Cập nhật tên điện thoại
    void setCustomerId(const std::string& val);       // Cập nhật mã khách hàng
    void setCreatedAt(const DateTime& val);           // Cập nhật thời điểm tiếp nhận
    void setStatus(WarrantyStatus val);               // Cập nhật trạng thái xử lý
    void setIssueDescription(const std::string& val); // Cập nhật mô tả lỗi
    void setTechnicianNote(const std::string& val);   // Cập nhật ghi chú kỹ thuật viên
    void setResolution(const std::string& val);       // Cập nhật kết quả xử lý
    void setUpdatedAt(const DateTime& val);           // Cập nhật thời điểm sửa đổi gần nhất

    // Làm sạch chuỗi văn bản (thay '|', xuống dòng/tab) và cắt an toàn theo ranh giới ký tự UTF-8 (tối đa maxLen ký tự)
    static std::string sanitizeText(const std::string& text, size_t maxLen = 500);

    // Tuần tự hóa thành dòng 11 cột lưu tệp WarrantyRequests.txt
    std::string toFileString() const;
    // Factory Method: đọc và xác thực dòng 11 cột (kiểm tra chuẩn mã WREQ và miền trạng thái 0..3)
    static WarrantyRequest fromFileLine(const std::string& line);
};

// ================= CÀI ĐẶT LỚP WARRANTYREQUEST =================

inline WarrantyRequest::WarrantyRequest()
    : id(""), orderId(""), phoneId(""), phoneName(""), customerId(""),
      createdAt(AppClock::now()), status(WarrantyStatus::RECEIVED),
      issueDescription(""), technicianNote(""), resolution(""),
      updatedAt(AppClock::now()) {}

inline WarrantyRequest::WarrantyRequest(const std::string& id,
                                        const std::string& orderId,
                                        const std::string& phoneId,
                                        const std::string& phoneName,
                                        const std::string& customerId,
                                        const DateTime& createdAt,
                                        WarrantyStatus status,
                                        const std::string& issueDescription,
                                        const std::string& technicianNote,
                                        const std::string& resolution,
                                        const DateTime& updatedAt)
    : id(id), orderId(orderId), phoneId(phoneId), phoneName(phoneName),
      customerId(customerId), createdAt(createdAt), status(status),
      issueDescription(issueDescription), technicianNote(technicianNote),
      resolution(resolution), updatedAt(updatedAt) {}

inline std::string WarrantyRequest::getId() const { return id; }
inline std::string WarrantyRequest::getID() const { return id; }
inline std::string WarrantyRequest::getOrderId() const { return orderId; }
inline std::string WarrantyRequest::getPhoneId() const { return phoneId; }
inline std::string WarrantyRequest::getPhoneName() const { return phoneName; }
inline std::string WarrantyRequest::getCustomerId() const { return customerId; }
inline DateTime WarrantyRequest::getCreatedAt() const { return createdAt; }
inline WarrantyStatus WarrantyRequest::getStatus() const { return status; }
inline std::string WarrantyRequest::getIssueDescription() const { return issueDescription; }
inline std::string WarrantyRequest::getTechnicianNote() const { return technicianNote; }
inline std::string WarrantyRequest::getResolution() const { return resolution; }
inline DateTime WarrantyRequest::getUpdatedAt() const { return updatedAt; }

inline void WarrantyRequest::setId(const std::string& val) { id = val; }
inline void WarrantyRequest::setID(const std::string& val) { id = val; }
inline void WarrantyRequest::setOrderId(const std::string& val) { orderId = val; }
inline void WarrantyRequest::setPhoneId(const std::string& val) { phoneId = val; }
inline void WarrantyRequest::setPhoneName(const std::string& val) { phoneName = val; }
inline void WarrantyRequest::setCustomerId(const std::string& val) { customerId = val; }
inline void WarrantyRequest::setCreatedAt(const DateTime& val) { createdAt = val; }
inline void WarrantyRequest::setStatus(WarrantyStatus val) { status = val; }
inline void WarrantyRequest::setIssueDescription(const std::string& val) { issueDescription = val; }
inline void WarrantyRequest::setTechnicianNote(const std::string& val) { technicianNote = val; }
inline void WarrantyRequest::setResolution(const std::string& val) { resolution = val; }
inline void WarrantyRequest::setUpdatedAt(const DateTime& val) { updatedAt = val; }

// Chuẩn hóa văn bản nhập vào: thay ký tự phân tách/điều khiển và cắt theo đúng ranh giới ký tự UTF-8 (1–4 byte)
inline std::string WarrantyRequest::sanitizeText(const std::string& text, size_t maxLen) {
    if (text.empty()) return "";
    std::string s = text;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '|') {
            s[i] = '/';
        } else if (s[i] == '\r' || s[i] == '\n' || s[i] == '\t') {
            s[i] = ' ';
        }
    }
    s = StringHelper::trim(s);
    if (s.empty()) return "";

    // Duyệt từng điểm mã UTF-8 (1..4 byte) để giới hạn tối đa maxLen ký tự mà không cắt giữa chuỗi byte
    size_t bytePos = 0;
    size_t charCount = 0;
    while (bytePos < s.size() && charCount < maxLen) {
        unsigned char c = static_cast<unsigned char>(s[bytePos]);
        size_t charBytes = 1;
        if ((c & 0x80) == 0x00) {
            charBytes = 1;
        } else if ((c & 0xE0) == 0xC0) {
            charBytes = 2;
        } else if ((c & 0xF0) == 0xE0) {
            charBytes = 3;
        } else if ((c & 0xF8) == 0xF0) {
            charBytes = 4;
        } else {
            charBytes = 1;
        }

        if (bytePos + charBytes > s.size()) {
            break; // Ngừng cắt nếu byte cuối của chuỗi bị cụt, tránh sinh UTF-8 hỏng
        }
        bytePos += charBytes;
        charCount++;
    }

    return s.substr(0, bytePos);
}

// Xuất dòng chuẩn 11 cột cho WarrantyRequests.txt
inline std::string WarrantyRequest::toFileString() const {
    return TextCodec::escapeField(id) + "|" +
           TextCodec::escapeField(orderId) + "|" +
           TextCodec::escapeField(phoneId) + "|" +
           TextCodec::escapeField(phoneName) + "|" +
           TextCodec::escapeField(customerId) + "|" +
           createdAt.toString() + "|" +
           std::to_string(static_cast<int>(status)) + "|" +
           TextCodec::escapeField(issueDescription) + "|" +
           TextCodec::escapeField(technicianNote) + "|" +
           TextCodec::escapeField(resolution) + "|" +
           updatedAt.toString();
}

// Factory Method: đọc và xác thực dòng 11 cột từ WarrantyRequests.txt (trả về đối tượng rỗng nếu không hợp lệ)
inline WarrantyRequest WarrantyRequest::fromFileLine(const std::string& line) {
    Vector<std::string> parts = TextCodec::splitFields(line, '|');
    if (parts.getSize() != 11) {
        return WarrantyRequest(); // Sai số cột quy định (phải đủ đúng 11 cột)
    }

    std::string reqId = StringHelper::trim(TextCodec::unescape(parts[0]));
    if (!IdGenerator::isValidId(reqId, "WREQ", true)) {
        return WarrantyRequest(); // Mã phiếu không đúng định dạng chuẩn WREQ-ddmmyyyy-xxxxxx
    }

    std::string ordId = StringHelper::trim(TextCodec::unescape(parts[1]));
    std::string phnId = StringHelper::trim(TextCodec::unescape(parts[2]));
    std::string phnName = TextCodec::unescape(parts[3]);
    std::string custId = StringHelper::trim(TextCodec::unescape(parts[4]));

    std::string createdStr = StringHelper::trim(parts[5]);
    DateTime created = DateTime::fromString(createdStr);

    std::string statusStr = StringHelper::trim(parts[6]);
    int statusInt = 0;
    try {
        statusInt = std::stoi(statusStr);
    } catch (...) {
        return WarrantyRequest();
    }
    if (statusInt < 0 || statusInt > 3) {
        return WarrantyRequest(); // Mã trạng thái ngoài miền hợp lệ 0..3
    }
    WarrantyStatus stat = static_cast<WarrantyStatus>(statusInt);

    std::string issue = TextCodec::unescape(parts[7]);
    std::string techNote = TextCodec::unescape(parts[8]);
    std::string res = TextCodec::unescape(parts[9]);

    std::string updatedStr = StringHelper::trim(parts[10]);
    DateTime updated = DateTime::fromString(updatedStr);

    return WarrantyRequest(reqId, ordId, phnId, phnName, custId,
                           created, stat, issue, techNote, res, updated);
}

#endif // WARRANTYREQUEST_H
