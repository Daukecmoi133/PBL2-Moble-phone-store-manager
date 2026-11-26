// ĐỐI TƯỢNG KHÁCH HÀNG
#ifndef CUSTOMER_H
#define CUSTOMER_H

#include "People.h"
#include "Account.h"
#include "../utils/TextCodec.h"

class Customer : public People {
private:
    int points;         // Điểm tích lũy thành viên
    Account account;    // Tài khoản đăng nhập

public:
    Customer(); // Tạo khách hàng mới với điểm tích lũy bằng 0
    Customer(std::string id, Name name, std::string phone, std::string email, 
             std::string address, std::string username, std::string password, int points = 0); // Tạo khách hàng cùng thông tin cá nhân và đăng nhập

    int getPoints() const; // Lấy số điểm tích lũy
    void setPoints(int p); // Gán số điểm tích lũy
    void addPoints(int p); // Cộng thêm điểm dương vào số dư
    bool deductPoints(int p); // Trừ điểm nếu số dư đủ, trả về kết quả

    Account& getAccount(); // Lấy tài khoản để có thể chỉnh sửa
    const Account& getAccount() const; // Lấy tài khoản chỉ đọc
    void setAccount(const Account& acc); // Gán tài khoản cho khách hàng

    // Định dạng lưu file Customers.txt
    std::string toFileString() const;

    // Đọc và phân tích một dòng từ Customers.txt
    static Customer fromFileLine(const std::string& line);
};

// ================= IMPLEMENTATION =================

// Hàm dựng mặc định
inline Customer::Customer() 
    : People(), points(0), account("", "", RoleType::CUSTOMER) {}

// Hàm dựng đủ tham số
inline Customer::Customer(std::string id, Name name, std::string phone, std::string email, 
                          std::string address, std::string username, std::string password, int points)
    : People(id, name, phone, email, address), points(points),
      account(username, password, RoleType::CUSTOMER) {}

// Hàm setter / getter cho điểm tích lũy
inline int Customer::getPoints() const { return points; }
inline void Customer::setPoints(int p) { points = p; }

// Hàm tăng điểm tích lũy lên +p
inline void Customer::addPoints(int p) {
    if (p > 0) points += p;
}

// Hàm giảm điểm tích lũy đi -p
inline bool Customer::deductPoints(int p) {
    if (p <= points) {
        points -= p;
        return true;
    }
    return false;
}

// Hàm trả về tài khoản của khách hàng - cho phép thay đổi tài khoản đã trả về
inline Account& Customer::getAccount() { return account; }

// Hàm trả về tài khoản của khách hàng - không cho phép thay đổi tài khoản đã trả về
inline const Account& Customer::getAccount() const { return account; }

// Hàm setter tài khoản của khách hàng
inline void Customer::setAccount(const Account& acc) { account = acc; }

// Hàm trả về cấu trúc dữ liệu trong file .txt
// Format: id|firstName|middleName|lastName|phoneNumber|email|username|passwordHash|points|address|accountId|active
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

// Phân tích dòng dữ liệu từ Customers.txt thành đối tượng Customer
inline Customer Customer::fromFileLine(const std::string& line) {
    Vector<std::string> parts = TextCodec::splitFields(line, '|');
    if (parts.getSize() < 10) return Customer(); // Dòng không hợp lệ

    std::string id       = StringHelper::trim(TextCodec::unescape(parts[0]));
    Name name(TextCodec::unescape(parts[1]), TextCodec::unescape(parts[2]), TextCodec::unescape(parts[3]));
    std::string phone    = StringHelper::trim(TextCodec::unescape(parts[4]));
    std::string email    = StringHelper::trim(TextCodec::unescape(parts[5]));
    std::string username = TextCodec::unescape(parts[6]);
    std::string password = TextCodec::unescape(parts[7]); // Giá trị đã lưu: hash PBKDF2 hoặc plaintext cũ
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
        // Chỉ "0" mới là tài khoản bị vô hiệu hóa; thiếu/giá trị khác = đang hoạt động
        customer.getAccount().setActive(StringHelper::trim(parts[11]) != "0");
    }
    return customer;
}

#endif // CUSTOMER_H
