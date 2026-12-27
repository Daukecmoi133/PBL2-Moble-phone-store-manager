/*
 * Tệp: Employee.h
 * Vai trò OOP: Lớp cơ sở trừu tượng (Abstract Base Class) `Employee` kế thừa từ `People`
 *              và hợp thành với `Account`, thể hiện rõ tính trừu tượng và đa hình thông qua
 *              3 phương thức thuần ảo: `getRole()`, `getRoleType()`, và `clone()` (mẫu Prototype).
 *              Các lớp dẫn xuất cụ thể: `AdminEmployee`, `SalesEmployee`, `WarehouseEmployee`.
 *              Cung cấp Factory Method `fromFileLine` cấp phát đúng lớp con theo mã chức vụ.
 * Định dạng tệp `Employee.txt` (13 cột phân tách bằng '|', tương thích ngược bản ghi 10–12 cột):
 *   id|firstName|middleName|lastName|phoneNumber|email|username|passwordHash|role|address|salary|accountId|active
 *   (Quy ước mã cột role: 1 = Admin, 2 = Bán hàng, 3 = Kho)
 */
#ifndef EMPLOYEE_H
#define EMPLOYEE_H

#include "People.h"
#include "Account.h"
#include "../utils/StringHelper.h"
#include "../utils/TextCodec.h"

// Lớp trừu tượng đại diện cho nhân viên hệ thống (không thể khởi tạo trực tiếp)
class Employee : public People {
protected:
    Account account; // Tài khoản đăng nhập và quyền hạn của nhân viên (quan hệ hợp thành)
    double salary;   // Mức lương cơ bản (VNĐ)

public:
    Employee(); // Hàm dựng mặc định
    Employee(std::string id, Name name, std::string phone, std::string email, 
             std::string address, std::string username, std::string password, 
             RoleType roleType, double salary = 0.0); // Hàm dựng khởi tạo đầy đủ thông tin nhân viên
    virtual ~Employee() = default; // Hàm hủy ảo bảo đảm giải phóng đúng lớp con qua con trỏ Employee*
    Employee(const Employee&) = default; // Hàm dựng sao chép mặc định phục vụ clone() của lớp con
    Employee& operator=(const Employee&) = default; // Toán tử gán sao chép mặc định

    // Mẫu thiết kế Prototype: tạo bản sao đa hình trên heap, tránh cắt xén đối tượng (object slicing)
    virtual Employee* clone() const = 0;

    // Truy xuất và cập nhật tài khoản, mức lương
    Account& getAccount();               // Lấy tham chiếu tài khoản để chỉnh sửa
    const Account& getAccount() const;   // Lấy tham chiếu hằng tài khoản (chỉ đọc)
    void setAccount(const Account& acc); // Gán đối tượng tài khoản mới

    double getSalary() const; // Lấy mức lương cơ bản
    void setSalary(double s); // Cập nhật mức lương cơ bản

    // Hai phương thức thuần ảo định danh chức vụ đa hình theo từng lớp con
    virtual std::string getRole() const = 0;  // Trả về tên chức vụ hiển thị tiếng Việt
    virtual RoleType getRoleType() const = 0; // Trả về mã enum RoleType tương ứng

    // Tuần tự hóa thông tin nhân viên thành dòng lưu tệp Employee.txt (có thể ghi đè ở lớp con)
    virtual std::string toFileString() const;

    // Factory Method: đọc dòng từ Employee.txt và cấp phát đúng đối tượng lớp dẫn xuất (Admin/Sales/Warehouse).
    // Lưu ý quản lý bộ nhớ: bên gọi chịu trách nhiệm giải phóng (delete) con trỏ trả về khi không còn dùng.
    static Employee* fromFileLine(const std::string& line);
};

// Lớp dẫn xuất cụ thể: Quản trị viên cửa hàng (RoleType::ADMIN)
class AdminEmployee : public Employee { 
public:
    AdminEmployee(); // Hàm dựng mặc định với vai trò Quản trị viên
    AdminEmployee(std::string id, Name name, std::string phone, std::string email, 
                  std::string address, std::string username, std::string password, double salary = 0.0); // Hàm dựng đủ tham số

    std::string getRole() const override;  // Ghi đè trả về tên chức vụ Quản trị viên
    RoleType getRoleType() const override; // Ghi đè trả về RoleType::ADMIN
    Employee* clone() const override;      // Mẫu Prototype: sao chép đa hình AdminEmployee
};

// Lớp dẫn xuất cụ thể: Nhân viên bán hàng (RoleType::SALE_EMPLOYEE)
class SalesEmployee : public Employee {
public:
    SalesEmployee(); // Hàm dựng mặc định với vai trò Nhân viên bán hàng
    SalesEmployee(std::string id, Name name, std::string phone, std::string email, 
                  std::string address, std::string username, std::string password, double salary = 0.0); // Hàm dựng đủ tham số

    std::string getRole() const override;  // Ghi đè trả về tên chức vụ Nhân viên bán hàng
    RoleType getRoleType() const override; // Ghi đè trả về RoleType::SALE_EMPLOYEE
    Employee* clone() const override;      // Mẫu Prototype: sao chép đa hình SalesEmployee
};

// Lớp dẫn xuất cụ thể: Nhân viên quản lý kho (RoleType::WAREHOUSE_EMPLOYEE)
class WarehouseEmployee : public Employee {
public:
    WarehouseEmployee(); // Hàm dựng mặc định với vai trò Nhân viên kho
    WarehouseEmployee(std::string id, Name name, std::string phone, std::string email, 
                      std::string address, std::string username, std::string password, double salary = 0.0); // Hàm dựng đủ tham số

    std::string getRole() const override;  // Ghi đè trả về tên chức vụ Nhân viên kho
    RoleType getRoleType() const override; // Ghi đè trả về RoleType::WAREHOUSE_EMPLOYEE
    Employee* clone() const override;      // Mẫu Prototype: sao chép đa hình WarehouseEmployee
};

// ================= CÀI ĐẶT LỚP EMPLOYEE & CÁC LỚP DẪN XUẤT =================

// --- Cài đặt Employee ---

inline Employee::Employee() 
    : People(), account("", "", RoleType::SALE_EMPLOYEE), salary(0.0) {}

inline Employee::Employee(std::string id, Name name, std::string phone, std::string email, 
                          std::string address, std::string username, std::string password, 
                          RoleType roleType, double salary)
    : People(id, name, phone, email, address), 
      account(username, password, roleType), salary(salary) {}

inline Account& Employee::getAccount() { return account; }
inline const Account& Employee::getAccount() const { return account; }
inline void Employee::setAccount(const Account& acc) { account = acc; }

inline double Employee::getSalary() const { return salary; }
inline void Employee::setSalary(double s) { salary = s; }

// Xuất dòng chuẩn 13 cột cho Employee.txt:
// id|firstName|middleName|lastName|phoneNumber|email|username|passwordHash|role|address|salary|accountId|active
inline std::string Employee::toFileString() const {
    // Ánh xạ RoleType sang mã số lưu tệp chuẩn (1=Admin, 2=Bán hàng, 3=Kho)
    int fileRoleCode = 0;
    if (getRoleType() == RoleType::ADMIN) {
        fileRoleCode = 1;
    } else if (getRoleType() == RoleType::SALE_EMPLOYEE) {
        fileRoleCode = 2;
    } else if (getRoleType() == RoleType::WAREHOUSE_EMPLOYEE) {
        fileRoleCode = 3;
    }

    return TextCodec::escapeField(id) + "|" +
           TextCodec::escapeField(name.firstName) + "|" +
           TextCodec::escapeField(name.middleName) + "|" +
           TextCodec::escapeField(name.lastName) + "|" +
           TextCodec::escapeField(phoneNumber) + "|" +
           TextCodec::escapeField(email) + "|" +
           TextCodec::escapeField(account.getUsername()) + "|" +
           TextCodec::escapeField(account.getPasswordHash()) + "|" +
           std::to_string(fileRoleCode) + "|" +
           TextCodec::escapeField(address) + "|" +
           StringHelper::formatMoneyDisk(salary) + "|" +
           TextCodec::escapeField(account.getID()) + "|" +
           (account.isActive() ? "1" : "0");
}

// Factory Method: phân tích dòng từ Employee.txt và khởi tạo đúng lớp dẫn xuất tương ứng.
// Trả về nullptr nếu dòng lỗi, dữ liệu số không hợp lệ hoặc mã vai trò không xác định.
inline Employee* Employee::fromFileLine(const std::string& line) {
    Vector<std::string> parts = TextCodec::splitFields(line, '|');
    if (parts.getSize() < 10) return nullptr; // Dòng thiếu số cột tối thiểu

    std::string id       = StringHelper::trim(TextCodec::unescape(parts[0]));
    Name name(TextCodec::unescape(parts[1]), TextCodec::unescape(parts[2]), TextCodec::unescape(parts[3]));
    std::string phone    = StringHelper::trim(TextCodec::unescape(parts[4]));
    std::string email    = StringHelper::trim(TextCodec::unescape(parts[5]));
    std::string username = TextCodec::unescape(parts[6]);
    std::string password = TextCodec::unescape(parts[7]); // Thông tin xác thực đã lưu: hash PBKDF2 hoặc plaintext cũ
    
    // Chuyển đổi an toàn mã chức vụ và mức lương, bắt ngoại lệ để tránh dừng chương trình khi tệp hỏng
    int roleInt = 0;
    double salary = 0.0;
    try {
        roleInt = std::stoi(StringHelper::trim(parts[8]));
        if (parts.getSize() >= 11 && !StringHelper::trim(parts[10]).empty()) {
            salary = std::stod(StringHelper::trim(parts[10]));
        }
    } catch (...) {
        return nullptr; // Dữ liệu số không hợp lệ
    }
    std::string address  = TextCodec::unescape(parts[9]);

    // Ánh xạ mã vai trò sang lớp dẫn xuất cụ thể (1=Admin, 2=Bán hàng, 3=Kho)
    Employee* employee = nullptr;
    if (roleInt == 1) {
        employee = new AdminEmployee(id, name, phone, email, address, username, password, salary);
    } else if (roleInt == 2) {
        employee = new SalesEmployee(id, name, phone, email, address, username, password, salary);
    } else if (roleInt == 3) {
        employee = new WarehouseEmployee(id, name, phone, email, address, username, password, salary);
    }
    if (employee != nullptr && parts.getSize() >= 12) {
        employee->getAccount().setID(StringHelper::trim(TextCodec::unescape(parts[11])));
    }
    if (employee != nullptr && parts.getSize() >= 13) {
        // Quy ước: chỉ "0" là tài khoản bị khóa; thiếu cột hoặc giá trị khác được hiểu là đang hoạt động
        employee->getAccount().setActive(StringHelper::trim(parts[12]) != "0");
    }
    return employee; // Trả về nullptr nếu mã vai trò không khớp 1..3
}

// --- Cài đặt AdminEmployee ---

inline AdminEmployee::AdminEmployee() : Employee() {
    account.setRole(Role(RoleType::ADMIN));
}

inline AdminEmployee::AdminEmployee(std::string id, Name name, std::string phone, std::string email, 
                                    std::string address, std::string username, std::string password, double salary)
    : Employee(id, name, phone, email, address, username, password, RoleType::ADMIN, salary) {}

inline std::string AdminEmployee::getRole() const {
    return "Quản trị viên (Admin)";
}

inline RoleType AdminEmployee::getRoleType() const {
    return RoleType::ADMIN;
}

inline Employee* AdminEmployee::clone() const {
    return new AdminEmployee(*this);
}

// --- Cài đặt SalesEmployee ---

inline SalesEmployee::SalesEmployee() : Employee() {
    account.setRole(Role(RoleType::SALE_EMPLOYEE));
}

inline SalesEmployee::SalesEmployee(std::string id, Name name, std::string phone, std::string email, 
                                    std::string address, std::string username, std::string password, double salary)
    : Employee(id, name, phone, email, address, username, password, RoleType::SALE_EMPLOYEE, salary) {}

inline std::string SalesEmployee::getRole() const {
    return "Nhân viên Bán hàng";
}

inline RoleType SalesEmployee::getRoleType() const {
    return RoleType::SALE_EMPLOYEE;
}

inline Employee* SalesEmployee::clone() const {
    return new SalesEmployee(*this);
}

// --- Cài đặt WarehouseEmployee ---

inline WarehouseEmployee::WarehouseEmployee() : Employee() {
    account.setRole(Role(RoleType::WAREHOUSE_EMPLOYEE));
}

inline WarehouseEmployee::WarehouseEmployee(std::string id, Name name, std::string phone, std::string email, 
                                            std::string address, std::string username, std::string password, double salary)
    : Employee(id, name, phone, email, address, username, password, RoleType::WAREHOUSE_EMPLOYEE, salary) {}

inline std::string WarehouseEmployee::getRole() const {
    return "Nhân viên Kho";
}

inline RoleType WarehouseEmployee::getRoleType() const {
    return RoleType::WAREHOUSE_EMPLOYEE;
}

inline Employee* WarehouseEmployee::clone() const {
    return new WarehouseEmployee(*this);
}

#endif // EMPLOYEE_H
