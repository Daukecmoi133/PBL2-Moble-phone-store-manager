/*
 * Tệp: Customer.h
 * Vai trò OOP: Lớp thực thể Khách hàng — kế thừa công khai từ `People` (quan hệ is-a)
 *              và hợp thành với `Account` (quan hệ has-a) cùng thuộc tính điểm tích lũy.
 *              Cung cấp Factory Method `fromFileLine` để khôi phục đối tượng từ tệp.
 * Định dạng tệp `Customers.txt` (12 cột phân tách bằng '|', hỗ trợ đọc bản ghi cũ 10–11 cột):
 *   id|firstName|middleName|lastName|phoneNumber|email|username|passwordHash|points|address|accountId|active
 */
#ifndef CUSTOMER_H
#define CUSTOMER_H

#include "People.h"
#include "Account.h"
#include "../utils/TextCodec.h"

// Thực thể khách hàng: kế thừa thông tin cá nhân từ People và sở hữu tài khoản đăng nhập
class Customer : public People {
private:
    int points;         // Điểm tích lũy thành viên
    Account account;    // Tài khoản đăng nhập gắn với vai trò RoleType::CUSTOMER

public:
    Customer(); // Hàm dựng mặc định (điểm tích lũy = 0, vai trò CUSTOMER)
    Customer(std::string id, Name name, std::string phone, std::string email, 
             std::string address, std::string username, std::string password, int points = 0); // Hàm dựng khởi tạo đầy đủ thông tin cá nhân, tài khoản và điểm

    // Quản lý điểm tích lũy thành viên
    int getPoints() const;    // Lấy số điểm tích lũy hiện tại
    void setPoints(int p);    // Gán số điểm tích lũy
    void addPoints(int p);    // Cộng thêm điểm dương vào số dư tích lũy
    bool deductPoints(int p); // Trừ điểm nếu số dư đủ; trả về false nếu không đủ điểm

    // Truy xuất và cập nhật tài khoản hợp thành
    Account& getAccount();             // Lấy tham chiếu tài khoản để chỉnh sửa
    const Account& getAccount() const; // Lấy tham chiếu hằng tài khoản (chỉ đọc)
    void setAccount(const Account& acc); // Gán lại đối tượng tài khoản

    // Tuần tự hóa ra định dạng dòng lưu tệp Customers.txt (12 cột)
    std::string toFileString() const;

    // Factory Method: phân tích một dòng dữ liệu từ Customers.txt thành đối tượng Customer
    static Customer fromFileLine(const std::string& line);
};

// ================= CÀI ĐẶT LỚP CUSTOMER =================

inline Customer::Customer() 
    : People(), points(0), account("", "", RoleType::CUSTOMER) {}

inline Customer::Customer(std::string id, Name name, std::string phone, std::string email, 
                          std::string address, std::string username, std::string password, int points)
    : People(id, name, phone, email, address), points(points),
      account(username, password, RoleType::CUSTOMER) {}

inline int Customer::getPoints() const { return points; }
inline void Customer::setPoints(int p) { points = p; }

// Chỉ cộng khi số điểm truyền vào dương
inline void Customer::addPoints(int p) {
    if (p > 0) points += p;
}

// Kiểm tra đủ số dư trước khi trừ điểm tích lũy
inline bool Customer::deductPoints(int p) {
    if (p <= points) {
        points -= p;
        return true;
    }
    return false;
}

inline Account& Customer::getAccount() { return account; }
inline const Account& Customer::getAccount() const { return account; }
inline void Customer::setAccount(const Account& acc) { account = acc; }

// Xuất dòng chuẩn 12 cột (có escape trường văn bản bằng TextCodec):
// id|firstName|middleName|lastName|phoneNumber|email|username|passwordHash|points|address|accountId|active
inline std::string Customer::toFileString() const {
    return TextCodec::escapeField(id) + "|" +
           TextCodec::escapeField(name.firstName) + "|" +
           TextCodec::escapeField(name.middleName) + "|" +
           TextCodec::escapeField(name.lastName) + "|" +
           TextCodec::escapeField(phoneNumber) + "|" +
           TextCodec::escapeField(email) + "|" +
           TextCodec::escapeField(account.getUsername()) + "|" +
           TextCodec::escapeField(account.getPasswordHash()) + "|" +
           std::to_string(points) + "|" +
           TextCodec::escapeField(address) + "|" +
           TextCodec::escapeField(account.getID()) + "|" +
           (account.isActive() ? "1" : "0");
}

// Factory Method: đọc dòng từ Customers.txt (tương thích ngược bản ghi 10–12 cột)
inline Customer Customer::fromFileLine(const std::string& line) {
    Vector<std::string> parts = TextCodec::splitFields(line, '|');
    if (parts.getSize() < 10) return Customer(); // Dòng thiếu cột tối thiểu

    std::string id       = StringHelper::trim(TextCodec::unescape(parts[0]));
    Name name(TextCodec::unescape(parts[1]), TextCodec::unescape(parts[2]), TextCodec::unescape(parts[3]));
    std::string phone    = StringHelper::trim(TextCodec::unescape(parts[4]));
    std::string email    = StringHelper::trim(TextCodec::unescape(parts[5]));
    std::string username = TextCodec::unescape(parts[6]);
    std::string password = TextCodec::unescape(parts[7]); // Thông tin xác thực đã lưu: hash PBKDF2 hoặc plaintext cũ
    int points = 0;
    try {
        points = std::stoi(StringHelper::trim(parts[8]));
    } catch (...) {
        return Customer();
    }
    std::string address  = TextCodec::unescape(parts[9]);

    Customer customer(id, name, phone, email, address, username, password, points);
    if (parts.getSize() >= 11) {
        customer.getAccount().setID(StringHelper::trim(TextCodec::unescape(parts[10])));
    }
    if (parts.getSize() >= 12) {
        // Quy ước: chỉ "0" là tài khoản bị khóa; thiếu cột hoặc giá trị khác được hiểu là đang hoạt động
        customer.getAccount().setActive(StringHelper::trim(parts[11]) != "0");
    }
    return customer;
}

#endif // CUSTOMER_H
