/*
 * Tệp: ImportReceipt.h
 * Vai trò OOP: Lớp thực thể Phiếu nhập kho — tái sử dụng `OrderDetail` qua quan hệ
 *              hợp thành `Vector<OrderDetail>` (trong ngữ cảnh nhập kho, `unitPrice`
 *              của `OrderDetail` biểu diễn đơn giá nhập), hợp thành `DateTime` và liên kết
 *              với `Supplier`, `Employee` qua mã định danh.
 * Định dạng tệp `StockReceipts.txt` (5 cột phân tách bằng '|'):
 *   id|supplierId|employeeId|importTime|details
 *   Trong đó `details` có dạng `phoneId,phoneName,quantity,importPrice;...`
 */
#ifndef IMPORTRECEIPT_H
#define IMPORTRECEIPT_H

#include <string>
#include "Order.h"
#include "../utils/AppClock.h"
#include "../utils/DateTime.h"
#include "../utils/StringHelper.h"
#include "../utils/TextCodec.h"
#include "../core/Vector.h"

// Thực thể phiếu nhập hàng từ nhà cung cấp vào kho cửa hàng
class ImportReceipt {
private:
    std::string id;                   // Mã phiếu nhập kho
    std::string supplierId;           // Mã nhà cung cấp liên kết
    std::string employeeId;           // Mã nhân viên lập phiếu nhập
    Vector<OrderDetail> details;      // Danh sách dòng hàng nhập (unitPrice lưu đơn giá nhập)
    DateTime importTime;              // Thời điểm lập phiếu nhập

public:
    ImportReceipt(); // Hàm dựng mặc định lấy thời điểm hiện tại
    ImportReceipt(std::string id, std::string supId, std::string empId); // Hàm dựng khởi tạo phiếu nhập gắn với nhà cung cấp và nhân viên

    // Các phương thức truy xuất thuộc tính (Getters)
    std::string getID() const;                     // Lấy mã phiếu nhập
    std::string getSupplierId() const;             // Lấy mã nhà cung cấp
    std::string getEmployeeId() const;             // Lấy mã nhân viên lập phiếu
    const Vector<OrderDetail>& getDetails() const; // Lấy danh sách chi tiết nhập hàng (chỉ đọc)
    DateTime getImportTime() const;                // Lấy thời điểm lập phiếu

    // Các phương thức cập nhật thuộc tính (Setters)
    void setID(const std::string& receiptId);      // Cập nhật mã phiếu nhập
    void setSupplierId(const std::string& supId);  // Cập nhật mã nhà cung cấp
    void setEmployeeId(const std::string& empId);  // Cập nhật mã nhân viên lập phiếu
    void setImportTime(const DateTime& dt);        // Cập nhật thời điểm nhập

    // Nghiệp vụ nhập hàng và tuần tự hóa
    void addDetail(const OrderDetail& detail); // Thêm một dòng sản phẩm vào phiếu nhập
    double calculateTotal() const;             // Tính tổng giá trị phiếu nhập kho
    std::string toFileString() const;          // Tuần tự hóa phiếu nhập thành dòng 5 cột lưu StockReceipts.txt

    // Factory Method: phân tích một dòng dữ liệu từ StockReceipts.txt thành ImportReceipt
    static ImportReceipt fromFileLine(const std::string& line);
};

// ================= CÀI ĐẶT LỚP IMPORTRECEIPT =================

inline ImportReceipt::ImportReceipt() 
    : id(""), supplierId(""), employeeId(""), importTime(AppClock::now()) {}

inline ImportReceipt::ImportReceipt(std::string id, std::string supId, std::string empId)
    : id(id), supplierId(supId), employeeId(empId), importTime(AppClock::now()) {}

inline std::string ImportReceipt::getID() const { return id; }
inline std::string ImportReceipt::getSupplierId() const { return supplierId; }
inline std::string ImportReceipt::getEmployeeId() const { return employeeId; }
inline const Vector<OrderDetail>& ImportReceipt::getDetails() const { return details; }
inline DateTime ImportReceipt::getImportTime() const { return importTime; }

inline void ImportReceipt::setID(const std::string& receiptId) { id = receiptId; }
inline void ImportReceipt::setSupplierId(const std::string& supId) { supplierId = supId; }
inline void ImportReceipt::setEmployeeId(const std::string& empId) { employeeId = empId; }
inline void ImportReceipt::setImportTime(const DateTime& dt) { importTime = dt; }

inline void ImportReceipt::addDetail(const OrderDetail& detail) {
    details.push_back(detail);
}

inline double ImportReceipt::calculateTotal() const {
    double total = 0.0;
    for (int i = 0; i < details.getSize(); ++i) {
        total += details[i].getSubtotal();
    }
    return total;
}

// Xuất dòng chuẩn 5 cột cho StockReceipts.txt: id|supplierId|employeeId|importTime|details
inline std::string ImportReceipt::toFileString() const {
    std::string line = TextCodec::escapeField(id) + "|" +
                       TextCodec::escapeField(supplierId) + "|" +
                       TextCodec::escapeField(employeeId) + "|" +
                       importTime.toString() + "|";
    for (int i = 0; i < details.getSize(); ++i) {
        line += TextCodec::escapeSubField(details[i].getPhoneId()) + "," +
                TextCodec::escapeSubField(details[i].getPhoneName()) + "," +
                std::to_string(details[i].getQuantity()) + "," +
                StringHelper::formatMoneyDisk(details[i].getUnitPrice());
        if (i < details.getSize() - 1) line += ";";
    }
    return line;
}

// Factory Method: đọc dòng từ StockReceipts.txt thành đối tượng ImportReceipt
// Định dạng: id|supplierId|employeeId|importTime|details
inline ImportReceipt ImportReceipt::fromFileLine(const std::string& line) {
    Vector<std::string> parts = TextCodec::splitFields(line, '|');
    if (parts.getSize() < 5) return ImportReceipt(); // Dòng thiếu số cột tối thiểu

    ImportReceipt rec;
    rec.setID(StringHelper::trim(TextCodec::unescape(parts[0])));
    rec.setSupplierId(StringHelper::trim(TextCodec::unescape(parts[1])));
    rec.setEmployeeId(StringHelper::trim(TextCodec::unescape(parts[2])));
    rec.setImportTime(DateTime::fromString(StringHelper::trim(parts[3])));

    // Phân tích danh sách chi tiết nhập: phoneId,phoneName,quantity,importPrice;...
    std::string detailStr = parts[4];
    if (!StringHelper::trim(detailStr).empty()) {
        Vector<std::string> detailTokens = TextCodec::splitFields(detailStr, ';');
        for (int i = 0; i < detailTokens.getSize(); ++i) {
            if (StringHelper::trim(detailTokens[i]).empty()) continue;
            Vector<std::string> d = TextCodec::splitFields(detailTokens[i], ',');
            if (d.getSize() >= 4) {
                try {
                    OrderDetail od(
                        StringHelper::trim(TextCodec::unescape(d[0])),
                        TextCodec::unescape(d[1]),
                        std::stoi(StringHelper::trim(d[2])),
                        std::stod(StringHelper::trim(d[3]))
                    );
                    rec.addDetail(od);
                } catch (...) {
                    // Bỏ qua dòng chi tiết bị lỗi định dạng
                }
            }
        }
    }
    return rec;
}

#endif // IMPORTRECEIPT_H
