// ============================================================================
// AUTH SERVICE - Tầng xác thực và phân quyền đăng nhập
// ----------------------------------------------------------------------------
// Vai trò:
// - Điều phối quá trình xác thực người dùng thông qua EmployeeService và
//   CustomerService; không sao chép logic xử lý mật khẩu/tài khoản.
// Cấu trúc dữ liệu sử dụng (gián tiếp qua EmployeeService & CustomerService):
// - HashTable O(1) tra cứu theo tên đăng nhập (username) và số điện thoại.
// Ràng buộc nghiệp vụ cốt lõi:
// - Ưu tiên kiểm tra tài khoản Nhân viên trước Khách hàng (hệ thống quản trị).
// - Hỗ trợ đăng nhập bằng tên đăng nhập hoặc số điện thoại (đã cắt khoảng trắng).
// - Kiểm tra lỗi nạp tệp dữ liệu, trạng thái kích hoạt (isActive) và đối chiếu
//   mật khẩu đã băm (verifyPassword).
// ============================================================================
#ifndef AUTHSERVICE_H
#define AUTHSERVICE_H

#include <string>
#include "../models/Employee.h"
#include "../models/Customer.h"
#include "EmployeeService.h"
#include "CustomerService.h"

// Kết quả đăng nhập – chứa đầy đủ thông tin để tầng UI phân luồng theo vai trò
struct LoginResult {
    bool success;             // Trạng thái đăng nhập (thành công / thất bại)
    RoleType role;            // Vai trò/chức vụ của người dùng sau xác thực
    std::string userId;       // Mã thực thể (EMP-... hoặc CUS-...)
    std::string fullName;     // Họ tên hiển thị trên giao diện
    std::string errorMessage; // Thông báo kết quả hoặc lý do thất bại

    LoginResult() : success(false), role(RoleType::CUSTOMER) {}
};

// AuthService: Điều phối xác thực tập trung từ EmployeeService và CustomerService
// Quy tắc ưu tiên: kiểm tra tài khoản Nhân viên trước, sau đó đến Khách hàng
class AuthService {
private:
    EmployeeService& empService;
    CustomerService& custService;

public:
    AuthService(EmployeeService& es, CustomerService& cs);

    // Đăng nhập bằng tên đăng nhập hoặc số điện thoại; kiểm tra Nhân viên trước rồi Khách hàng
    LoginResult login(const std::string& usernameOrPhone, const std::string& password);

    // Kiểm tra tên đăng nhập đã tồn tại ở nhóm Nhân viên hoặc Khách hàng hay chưa (O(1))
    bool usernameExists(const std::string& username) const;

    // Kiểm tra số điện thoại đã tồn tại ở nhóm Nhân viên hoặc Khách hàng hay chưa (O(1))
    bool phoneExists(const std::string& phone) const;

    // Tra cứu đối tượng Employee theo username hoặc số điện thoại (nullptr nếu không tồn tại)
    Employee* getEmployee(const std::string& username);
    Employee* getEmployeeByPhone(const std::string& phone);

    // Tra cứu đối tượng Customer theo username hoặc số điện thoại (nullptr nếu không tồn tại)
    Customer* getCustomer(const std::string& username);
    Customer* getCustomerByPhone(const std::string& phone);
};

// ================= IMPLEMENTATION =================

inline AuthService::AuthService(EmployeeService& es, CustomerService& cs)
    : empService(es), custService(cs) {}

// Thực hiện xác thực đăng nhập: kiểm tra đầu vào, trạng thái nạp tệp,
// ưu tiên tra cứu Nhân viên trước rồi đến Khách hàng; phân biệt rõ nguyên nhân lỗi
inline LoginResult AuthService::login(const std::string& usernameOrPhone, const std::string& password) {
    LoginResult result;

    // Cắt khoảng trắng đầu/cuối khóa đăng nhập (tránh phụ thuộc trực tiếp vào StringHelper)
    std::string uname = usernameOrPhone;
    while (!uname.empty() && (uname.front() == ' ' || uname.front() == '\t')) uname.erase(uname.begin());
    while (!uname.empty() && (uname.back() == ' ' || uname.back() == '\t')) uname.pop_back();

    if (uname.empty() || password.empty()) {
        result.errorMessage = "Tên đăng nhập / Số điện thoại và mật khẩu không được để trống!";
        return result;
    }

    if (empService.hasLoadError() || custService.hasLoadError()) {
        result.errorMessage = "Lỗi đọc dữ liệu tài khoản từ tệp tin!";
        return result;
    }

    // 1. Tìm trong nhân viên trước (theo username hoặc số điện thoại)
    Employee* emp = empService.getEmployeeByUsername(uname);
    if (emp == nullptr) {
        emp = empService.getEmployeeByPhone(uname);
    }
    if (emp != nullptr) {
        if (!emp->getAccount().isActive()) {
            result.errorMessage = "Tài khoản đã bị vô hiệu hóa!";
            return result;
        }
        if (!emp->getAccount().verifyPassword(password)) {
            result.errorMessage = "Mật khẩu không chính xác!";
            return result;
        }
        result.success = true;
        result.role = emp->getRoleType();
        result.userId = emp->getID();
        result.fullName = emp->getName().getFullName();
        result.errorMessage = "Đăng nhập thành công!";
        return result;
    }

    // 2. Tìm trong khách hàng (theo username hoặc số điện thoại)
    Customer* cust = custService.getCustomerByUsername(uname);
    if (cust == nullptr) {
        cust = custService.getCustomerByPhone(uname);
    }
    if (cust != nullptr) {
        if (!cust->getAccount().isActive()) {
            result.errorMessage = "Tài khoản đã bị vô hiệu hóa!";
            return result;
        }
        if (!cust->getAccount().verifyPassword(password)) {
            result.errorMessage = "Mật khẩu không chính xác!";
            return result;
        }
        result.success = true;
        result.role = RoleType::CUSTOMER;
        result.userId = cust->getID();
        result.fullName = cust->getName().getFullName();
        result.errorMessage = "Đăng nhập thành công!";
        return result;
    }

    // Không tìm thấy ở đâu → thất bại
    result.errorMessage = "Tài khoản không tồn tại hoặc đã bị khóa!";
    return result;
}

// Kiểm tra username đã tồn tại trong hệ thống chưa
inline bool AuthService::usernameExists(const std::string& username) const {
    return empService.getEmployeeByUsername(username) != nullptr ||
           custService.getCustomerByUsername(username) != nullptr;
}

// Kiểm tra số điện thoại đã tồn tại cho bất kỳ tài khoản nào chưa
inline bool AuthService::phoneExists(const std::string& phone) const {
    if (phone.empty()) return false;
    return empService.phoneExists(phone) || custService.phoneExists(phone);
}

// Lấy Employee theo username (nullptr nếu không phải nhân viên)
inline Employee* AuthService::getEmployee(const std::string& username) {
    return empService.getEmployeeByUsername(username);
}

// Lấy Employee theo số điện thoại (nullptr nếu không phải nhân viên)
inline Employee* AuthService::getEmployeeByPhone(const std::string& phone) {
    return empService.getEmployeeByPhone(phone);
}

// Lấy Customer theo username (nullptr nếu không phải khách hàng)
inline Customer* AuthService::getCustomer(const std::string& username) {
    return custService.getCustomerByUsername(username);
}

// Lấy Customer theo số điện thoại (nullptr nếu không phải khách hàng)
inline Customer* AuthService::getCustomerByPhone(const std::string& phone) {
    return custService.getCustomerByPhone(phone);
}

#endif // AUTHSERVICE_H