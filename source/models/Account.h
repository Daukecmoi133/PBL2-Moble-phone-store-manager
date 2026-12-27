/*
 * Tệp: Account.h
 * Vai trò OOP: Định nghĩa cặp lớp phân quyền và xác thực (`Role` và `Account`).
 *              `Role` quản lý tập quyền theo mô hình RBAC (hợp thành `Vector<Permission>`).
 *              `Account` hợp thành với `Role` và được hợp thành trong `Customer`, `Employee`.
 * Bảo mật mật khẩu: Sử dụng `PasswordHasher` (PBKDF2) để băm mật khẩu trước khi lưu,
 *                   từ chối xác thực nếu mật khẩu chưa được băm (nguyên tắc fail-closed)
 *                   và hỗ trợ chuyển đổi an toàn dữ liệu plaintext cũ qua `ensureCredentialHashed()`.
 * Lưu trữ: Không lưu thành tệp riêng; các trường tài khoản được tuần tự hóa nhúng trong
 *          `Customers.txt` và `Employee.txt`.
 */
#ifndef ACCOUNT_H
#define ACCOUNT_H

#include <string>
#include "Common.h"
#include "../core/Vector.h"
#include "../utils/PasswordHasher.h"

// Lớp quản lý vai trò người dùng và tập quyền hạn tương ứng (mô hình RBAC)
class Role {
private:
    RoleType type;                  // Loại vai trò (Admin, Nhân viên bán hàng, Nhân viên kho, Khách hàng)
    Vector<Permission> permissions; // Danh sách các quyền hạn được cấp cho vai trò

public:
    Role(RoleType type = RoleType::CUSTOMER); // Hàm dựng gán vai trò và tự động nạp tập quyền mặc định

    RoleType getType() const;                        // Lấy loại vai trò hiện tại
    void setType(RoleType t);                        // Cập nhật loại vai trò
    bool hasPermission(Permission permission) const; // Kiểm tra vai trò có chứa quyền chỉ định không
    void addPermission(Permission permission);       // Cấp thêm quyền (tránh trùng lặp)
    void delPermission(Permission permission);       // Thu hồi quyền khỏi vai trò
};

// Lớp quản lý thông tin xác thực, trạng thái khóa/mở và quyền hạn của tài khoản
class Account {
private:
    std::string id;       // Mã định danh tài khoản (ACC-...)
    std::string username; // Tên đăng nhập
    std::string password; // Thông tin xác thực đã lưu: chuỗi hash PBKDF2 hoặc plaintext cũ chờ chuyển đổi
    Role role;            // Vai trò và tập quyền hạn (quan hệ hợp thành với Role)
    bool active;          // Trạng thái hoạt động (true: đang hoạt động, false: bị khóa)

public:
    Account(); // Hàm dựng mặc định tạo tài khoản đang hoạt động với vai trò CUSTOMER
    // Tham số passwordCredential nhận giá trị ĐÃ LƯU (chuỗi hash PBKDF2 hoặc plaintext cũ đọc từ tệp).
    // Tầng Service chịu trách nhiệm gọi ensureCredentialHashed() để băm dữ liệu cũ trước khi ghi tệp.
    Account(std::string username, std::string passwordCredential,
            RoleType roleType = RoleType::CUSTOMER, std::string id = "");

    std::string getID() const;                  // Lấy mã định danh tài khoản
    void setID(const std::string& id);          // Cập nhật mã định danh tài khoản
    std::string getUsername() const;            // Lấy tên đăng nhập
    std::string getPasswordHash() const;        // Lấy chuỗi xác thực đã lưu (dùng khi ghi tệp)
    Role getRole() const;                       // Lấy đối tượng vai trò và tập quyền
    RoleType getRoleType() const;               // Lấy loại vai trò (RoleType)
    void setRole(const Role& r);                // Cập nhật vai trò cho tài khoản
    void setUsername(const std::string& u);     // Cập nhật tên đăng nhập

    // Bảo mật mật khẩu PBKDF2
    bool setPassword(const std::string& plainPassword);        // Băm PBKDF2 mật khẩu mới rồi lưu; trả về false nếu băm lỗi (giữ nguyên giá trị cũ)
    void setPasswordHash(const std::string& storedCredential); // Gán nguyên chuỗi xác thực đã lưu khi nạp từ tệp hoặc hoàn nguyên (rollback)
    bool isPasswordHashed() const;                             // Kiểm tra chuỗi xác thực hiện tại đã ở định dạng hash PBKDF2 chưa
    bool ensureCredentialHashed();                             // Chuyển đổi mật khẩu dạng rõ cũ sang hash PBKDF2 mà không làm thay đổi mật khẩu gốc

    // Trạng thái tài khoản, xác thực và kiểm tra phân quyền
    bool isActive() const;                                                // Kiểm tra tài khoản có đang hoạt động không
    void setActive(bool a);                                               // Kích hoạt hoặc khóa tài khoản
    bool verifyPassword(const std::string& pass) const;                   // Đối chiếu mật khẩu qua PBKDF2 (từ chối nếu dữ liệu chưa được băm)
    bool authenticate(const std::string& user, const std::string& pass) const; // Xác thực đăng nhập đầy đủ (active + username + PBKDF2)
    bool hasPermission(Permission permission) const;                      // Ủy quyền kiểm tra quyền hạn cho đối tượng Role
};

// ================= CÀI ĐẶT LỚP ROLE =================

// Khởi tạo tập quyền mặc định tương ứng với từng vai trò trong hệ thống
inline Role :: Role(RoleType type) : type(type) {
    if (type == RoleType::ADMIN) {
        permissions.push_back(Permission::PRODUCT_VIEW);
        permissions.push_back(Permission::PRODUCT_CREATE);
        permissions.push_back(Permission::PRODUCT_UPDATE);
        permissions.push_back(Permission::PRODUCT_DELETE);
        permissions.push_back(Permission::ORDER_VIEW);
        permissions.push_back(Permission::ORDER_CREATE);
        permissions.push_back(Permission::INVOICE_CREATE);
        permissions.push_back(Permission::STOCK_VIEW);
        permissions.push_back(Permission::STOCK_UPDATE);
        permissions.push_back(Permission::EMPLOYEE_VIEW);
        permissions.push_back(Permission::EMPLOYEE_CREATE);
    } else if (type == RoleType::SALE_EMPLOYEE) {
        permissions.push_back(Permission::PRODUCT_VIEW);
        permissions.push_back(Permission::ORDER_VIEW);
        permissions.push_back(Permission::ORDER_CREATE);
        permissions.push_back(Permission::INVOICE_CREATE);
        permissions.push_back(Permission::STOCK_VIEW);
    } else if (type == RoleType::WAREHOUSE_EMPLOYEE) {
        permissions.push_back(Permission::PRODUCT_VIEW);
        permissions.push_back(Permission::STOCK_VIEW);
        permissions.push_back(Permission::STOCK_UPDATE);
    } else if (type == RoleType::CUSTOMER) {
        permissions.push_back(Permission::PRODUCT_VIEW);
        permissions.push_back(Permission::ORDER_CREATE);
    }
}

inline RoleType Role :: getType() const { 
    return type; 
}
inline void Role :: setType(RoleType t) { 
    type = t; 
}

inline bool Role :: hasPermission(Permission permission) const {
    for (int i = 0; i < permissions.getSize(); ++i) {
        if (permissions[i] == permission) {
            return true;
        }
    }
    return false;
}

inline void Role :: addPermission(Permission permission) {
    if (!hasPermission(permission)) {
        permissions.push_back(permission);
    }
}

inline void Role :: delPermission(Permission permission) {
    for (int i = 0; i < permissions.getSize(); ++i) {
        if (permissions[i] == permission) {
            permissions.removeAt(i);
            return;
        }
    }
}

// ================= CÀI ĐẶT LỚP ACCOUNT =================

inline Account :: Account() : id(""), username(""), password(""), role(RoleType::CUSTOMER), active(true) {}

inline Account :: Account(std::string username, std::string passwordCredential,
                          RoleType roleType, std::string id)
    : id(id), username(username), password(passwordCredential), role(roleType), active(true) {}

inline std::string Account :: getID() const { return id; }
inline void Account :: setID(const std::string& accountId) { id = accountId; }

inline std::string Account :: getUsername() const { 
    return username; 

}
inline std::string Account :: getPasswordHash() const {
    return password;
}

inline void Account :: setUsername(const std::string& u) { 
    username = u; 
}

// Luôn băm PBKDF2 trước khi ghi nhận mật khẩu mới; không bao giờ lưu mật khẩu dạng rõ
inline bool Account :: setPassword(const std::string& plainPassword) {
    std::string hashed = PasswordHasher::hash(plainPassword);
    if (hashed.empty()) return false;
    password = hashed;
    return true;
}

// Gán nguyên chuỗi xác thực đã lưu (phục vụ nạp từ tệp hoặc rollback khi lưu thất bại)
inline void Account :: setPasswordHash(const std::string& storedCredential) {
    password = storedCredential;
}

inline bool Account :: isPasswordHashed() const {
    return PasswordHasher::isHashed(password);
}

// Nâng cấp thông tin xác thực dạng rõ cũ sang chuỗi hash PBKDF2 mà không làm đổi mật khẩu người dùng
inline bool Account :: ensureCredentialHashed() {
    if (password.empty()) return false;
    if (PasswordHasher::isHashed(password)) return true;
    std::string hashed = PasswordHasher::hash(password);
    if (hashed.empty()) return false;
    password = hashed;
    return true;
}

inline Role Account :: getRole() const { 
    return role; 
}

inline RoleType Account :: getRoleType() const { 
    return role.getType(); 
}

inline void Account :: setRole(const Role& r) { 
    role = r; 
}

inline bool Account :: isActive() const { 
    return active; 
}

inline void Account :: setActive(bool a) { 
    active = a; 
}

// Từ chối xác thực nếu mật khẩu lưu trữ chưa được băm PBKDF2 nhằm tránh rò rỉ dữ liệu dạng rõ
inline bool Account :: verifyPassword(const std::string& pass) const {
    if (!PasswordHasher::isHashed(password)) {
        std::cerr << "[CANH BAO AN NINH] Tu choi xac thuc: Mat khau cua tai khoan '"
                  << username << "' chua duoc bam bang PBKDF2 (dang o dang ro).\n";
        return false;
    }
    return PasswordHasher::verify(pass, password);
}

// Chỉ xác thực thành công khi tài khoản đang mở khóa, khớp tên đăng nhập và đúng mật khẩu PBKDF2
inline bool Account :: authenticate(const std::string& user, const std::string& pass) const {
    return active && (username == user) && verifyPassword(pass);
}

inline bool Account :: hasPermission(Permission permission) const {
    return role.hasPermission(permission);
}

#endif // ACCOUNT_H
