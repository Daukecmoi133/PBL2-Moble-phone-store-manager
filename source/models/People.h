/*
 * Tệp: People.h
 * Vai trò OOP: Lớp cơ sở (Base Class) biểu diễn thông tin chung của con người/chủ thể
 *              liên hệ trong hệ thống; làm nền tảng kế thừa cho `Customer`, `Employee`
 *              và `Supplier`. Hợp thành với struct `Name` và cung cấp hàm hủy ảo
 *              (`virtual ~People()`) để giải phóng an toàn đối tượng qua con trỏ lớp cha.
 * Lưu trữ: Không lưu trực tiếp thành tệp riêng; các lớp dẫn xuất tự định nghĩa định dạng tệp.
 */
#ifndef PEOPLE_H
#define PEOPLE_H

#include <string>
#include "Common.h"

// Lớp cơ sở lưu trữ thông tin định danh và liên hệ dùng chung
class People {
protected:
    std::string id;          // Mã định danh cá nhân / đối tác (ID)
    Name name;               // Họ và tên (quan hệ hợp thành với struct Name)
    std::string phoneNumber; // Số điện thoại liên hệ
    std::string email;       // Địa chỉ thư điện tử (email)
    std::string address;     // Địa chỉ liên hệ / nơi cư trú

public:
    People(); // Hàm dựng mặc định
    People(std::string id, Name name, std::string phone, std::string email, std::string address); // Hàm dựng khởi tạo đầy đủ thông tin liên hệ
    virtual ~People() = default; // Hàm hủy ảo bảo đảm hủy đúng lớp dẫn xuất khi giải phóng đa hình
    People(const People&) = default; // Hàm dựng sao chép mặc định
    People& operator=(const People&) = default; // Toán tử gán sao chép mặc định

    // Các phương thức truy xuất thuộc tính (Getters)
    std::string getID() const;          // Lấy mã định danh
    Name getName() const;               // Lấy cấu trúc họ tên
    std::string getFullName() const;    // Lấy chuỗi họ tên đầy đủ
    std::string getPhoneNumber() const; // Lấy số điện thoại
    std::string getEmail() const;       // Lấy địa chỉ email
    std::string getAddress() const;     // Lấy địa chỉ liên hệ

    // Các phương thức cập nhật thuộc tính (Setters)
    void setID(const std::string& id);           // Cập nhật mã định danh
    void setName(const Name& name);              // Cập nhật cấu trúc họ tên
    void setPhoneNumber(const std::string& phone); // Cập nhật số điện thoại
    void setEmail(const std::string& email);     // Cập nhật địa chỉ email
    void setAddress(const std::string& address); // Cập nhật địa chỉ liên hệ
};

// ================= CÀI ĐẶT LỚP PEOPLE =================

inline People::People() 
    : id(""), name(), phoneNumber(""), email(""), address("") {}

inline People::People(std::string id, Name name, std::string phone, std::string email, std::string address)
    : id(id), name(name), phoneNumber(phone), email(email), address(address) {}

inline std::string People::getID() const { return id; }
inline Name People::getName() const { return name; }
inline std::string People::getFullName() const { return name.getFullName(); }
inline std::string People::getPhoneNumber() const { return phoneNumber; }
inline std::string People::getEmail() const { return email; }
inline std::string People::getAddress() const { return address; }

inline void People::setID(const std::string& id) { this->id = id; }
inline void People::setName(const Name& name) { this->name = name; }
inline void People::setPhoneNumber(const std::string& phone) { this->phoneNumber = phone; }
inline void People::setEmail(const std::string& email) { this->email = email; }
inline void People::setAddress(const std::string& address) { this->address = address; }

#endif // PEOPLE_H
