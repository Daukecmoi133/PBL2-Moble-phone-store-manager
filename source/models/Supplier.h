/*
 * Tệp: Supplier.h
 * Vai trò OOP: Lớp thực thể Nhà cung cấp — kế thừa công khai từ `People` (tái sử dụng
 *              thuộc tính `name` cho người đại diện liên hệ và các trường liên hệ chung),
 *              mở rộng thêm thông tin doanh nghiệp (`companyName`, `taxCode`).
 * Định dạng tệp `Suppliers.txt` (7 cột phân tách bằng '|'):
 *   id|companyName|taxCode|contactPerson|phoneNumber|email|address
 */
#ifndef SUPPLIER_H
#define SUPPLIER_H

#include "People.h"
#include "../utils/TextCodec.h"

// Thực thể nhà cung cấp hàng hóa (kế thừa từ People)
class Supplier : public People {
private:
    std::string companyName; // Tên công ty / doanh nghiệp cung cấp
    std::string taxCode;     // Mã số thuế doanh nghiệp

public:
    Supplier(); // Hàm dựng mặc định
    Supplier(std::string id, std::string companyName, std::string taxCode, 
             Name contactPerson, std::string phone, std::string email, std::string address); // Hàm dựng khởi tạo đầy đủ thông tin nhà cung cấp

    std::string getCompanyName() const;            // Lấy tên công ty
    void setCompanyName(const std::string& name);  // Cập nhật tên công ty

    std::string getTaxCode() const;                // Lấy mã số thuế
    void setTaxCode(const std::string& code);      // Cập nhật mã số thuế

    // Tuần tự hóa thành dòng 7 cột lưu tệp Suppliers.txt
    std::string toFileString() const;

    // Factory Method: phân tích một dòng dữ liệu từ Suppliers.txt thành đối tượng Supplier
    static Supplier fromFileLine(const std::string& line);
};

// ================= CÀI ĐẶT LỚP SUPPLIER =================

inline Supplier::Supplier() : People(), companyName(""), taxCode("") {}

inline Supplier::Supplier(std::string id, std::string companyName, std::string taxCode, 
                          Name contactPerson, std::string phone, std::string email, std::string address)
    : People(id, contactPerson, phone, email, address), 
      companyName(companyName), taxCode(taxCode) {}

inline std::string Supplier::getCompanyName() const { return companyName; }
inline void Supplier::setCompanyName(const std::string& name) { companyName = name; }

inline std::string Supplier::getTaxCode() const { return taxCode; }
inline void Supplier::setTaxCode(const std::string& code) { taxCode = code; }

// Xuất dòng chuẩn 7 cột: id|companyName|taxCode|contactPerson|phoneNumber|email|address
// Lưu ý: người liên hệ (contactPerson) được lưu gộp thành một chuỗi họ tên đầy đủ
inline std::string Supplier::toFileString() const {
    return TextCodec::escapeField(id) + "|" +
           TextCodec::escapeField(companyName) + "|" +
           TextCodec::escapeField(taxCode) + "|" +
           TextCodec::escapeField(name.getFullName()) + "|" +
           TextCodec::escapeField(phoneNumber) + "|" +
           TextCodec::escapeField(email) + "|" +
           TextCodec::escapeField(address);
}

// Factory Method: đọc dòng từ Suppliers.txt thành đối tượng Supplier
inline Supplier Supplier::fromFileLine(const std::string& line) {
    Vector<std::string> parts = TextCodec::splitFields(line, '|');
    if (parts.getSize() < 7) return Supplier(); // Dòng thiếu số cột tối thiểu

    std::string id          = StringHelper::trim(TextCodec::unescape(parts[0]));
    std::string companyName = TextCodec::unescape(parts[1]);
    std::string taxCode     = StringHelper::trim(TextCodec::unescape(parts[2]));
    // Người liên hệ lưu dưới dạng chuỗi họ tên đầy đủ nên đặt vào lastName để getFullName() trả nguyên vẹn
    std::string fullContact = TextCodec::unescape(parts[3]);
    Name contactName("", "", fullContact);
    std::string phone       = StringHelper::trim(TextCodec::unescape(parts[4]));
    std::string email       = StringHelper::trim(TextCodec::unescape(parts[5]));
    std::string address     = TextCodec::unescape(parts[6]);

    return Supplier(id, companyName, taxCode, contactName, phone, email, address);
}

#endif // SUPPLIER_H
