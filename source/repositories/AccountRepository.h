/**
 * @file AccountRepository.h
 * @brief Tầng truy xuất tài khoản theo mô hình Facade (tổng hợp từ Customer và Employee).
 *
 * - Tệp dữ liệu quản lý: KHÔNG quản lý tệp `.txt` riêng (tài khoản `Account` được nhúng
 *   trực tiếp trong `Customer` và `Employee`).
 * - Cấu trúc lưu trên RAM: Không sở hữu dữ liệu; chỉ giữ con trỏ tham chiếu tới
 *   `Vector<Customer>` và `Vector<Employee*>` do bên ngoài quản lý.
 * - Cơ chế ghi tệp & rollback: Không trực tiếp thực hiện I/O (việc ghi nguyên tử
 *   Atomic Write và rollback RAM thuộc trách nhiệm của `CustomerRepository` và
 *   `EmployeeRepository`).
 * - Trạng thái sử dụng: Không gắn trực tiếp trong luồng chính (được include tại `PBL2.h`,
 *   nhưng luồng xác thực hiện tại làm việc trực tiếp qua `CustomerRepository` và
 *   `EmployeeRepository`).
 */
#ifndef ACCOUNTREPOSITORY_H
#define ACCOUNTREPOSITORY_H

#include <iostream>
#include <string>
#include "../models/Account.h"
#include "../models/Customer.h"
#include "../models/Employee.h"
#include "../core/Vector.h"

/**
 * @class AccountRepository
 * @brief Facade tra cứu và xác thực tài khoản trên danh sách Customer và Employee.
 *
 * Lưu ý quyền sở hữu (ownership): Lớp này KHÔNG sở hữu và KHÔNG giải phóng
 * `customers` hay `employees`; vòng đời con trỏ thuộc về các Repository nguồn.
 */
class AccountRepository {
private:
    Vector<Customer>* customers;    // Con trỏ tham chiếu tới danh sách khách hàng (không sở hữu)
    Vector<Employee*>* employees;   // Con trỏ tham chiếu tới danh sách nhân viên (không sở hữu)

public:
    // Khởi tạo với con trỏ tham chiếu tới 2 danh sách ngoài (O(1), không nhận ownership)
    AccountRepository(Vector<Customer>* custList = nullptr, 
                      Vector<Employee*>* empList = nullptr);

    // Gán lại nguồn danh sách khách hàng / nhân viên (O(1))
    void setCustomers(Vector<Customer>* custList);
    void setEmployees(Vector<Employee*>* empList);

    // Xác thực đăng nhập theo username hoặc số điện thoại; ưu tiên kiểm tra Employee trước Customer.
    // Độ phức tạp: O(N_emp + N_cust). Ghi vai trò vào outRole và mã định danh vào outId nếu hợp lệ.
    bool authenticate(const std::string& usernameOrPhone, const std::string& password,
                      RoleType& outRole, std::string& outId) const;

    // Tìm tài khoản nhân viên theo username; trả về con trỏ để chỉnh sửa hoặc nullptr (O(N_emp))
    Account* findEmployeeAccount(const std::string& username);

    // Tìm tài khoản nhân viên theo số điện thoại định danh (O(N_emp))
    Account* findEmployeeAccountByPhone(const std::string& phone);

    // Tìm tài khoản khách hàng theo username; trả về con trỏ để chỉnh sửa hoặc nullptr (O(N_cust))
    Account* findCustomerAccount(const std::string& username);

    // Tìm tài khoản khách hàng theo số điện thoại định danh (O(N_cust))
    Account* findCustomerAccountByPhone(const std::string& phone);

    // Kiểm tra username đã tồn tại trên toàn hệ thống (Employee và Customer) hay chưa (O(N_emp + N_cust))
    bool usernameExists(const std::string& username) const;

    // Kiểm tra số điện thoại đã tồn tại trên toàn hệ thống hay chưa (O(N_emp + N_cust))
    bool phoneExists(const std::string& phone) const;
};

// ================= CÀI ĐẶT CHI TIẾT =================

inline AccountRepository::AccountRepository(Vector<Customer>* custList,
                                             Vector<Employee*>* empList)
    : customers(custList), employees(empList) {}

inline void AccountRepository::setCustomers(Vector<Customer>* custList) {
    customers = custList;
}

inline void AccountRepository::setEmployees(Vector<Employee*>* empList) {
    employees = empList;
}

// Xác thực đăng nhập theo username hoặc số điện thoại (duyệt tuyến tính O(N_emp + N_cust))
// Ưu tiên kiểm tra Employee trước để phục vụ tài khoản quản trị/nhân viên
inline bool AccountRepository::authenticate(const std::string& usernameOrPhone,
                                             const std::string& password,
                                             RoleType& outRole,
                                             std::string& outId) const {
    // Ưu tiên duyệt danh sách nhân viên
    if (employees != nullptr) {
        for (int i = 0; i < employees->getSize(); ++i) {
            Employee* emp = (*employees)[i];
            if (emp) {
                bool matchesUser = (emp->getAccount().getUsername() == usernameOrPhone);
                bool matchesPhone = (!emp->getPhoneNumber().empty() && emp->getPhoneNumber() == usernameOrPhone);
                if ((matchesUser || matchesPhone) && emp->getAccount().isActive() && emp->getAccount().verifyPassword(password)) {
                    outRole = emp->getRoleType();
                    outId = emp->getID();
                    return true;
                }
            }
        }
    }
    // Tiếp tục duyệt danh sách khách hàng nếu chưa khớp nhân viên
    if (customers != nullptr) {
        for (int i = 0; i < customers->getSize(); ++i) {
            const Customer& cust = (*customers)[i];
            bool matchesUser = (cust.getAccount().getUsername() == usernameOrPhone);
            bool matchesPhone = (!cust.getPhoneNumber().empty() && cust.getPhoneNumber() == usernameOrPhone);
            if ((matchesUser || matchesPhone) && cust.getAccount().isActive() && cust.getAccount().verifyPassword(password)) {
                outRole = RoleType::CUSTOMER;
                outId = cust.getID();
                return true;
            }
        }
    }
    return false;
}

// Tìm Account của nhân viên theo username (O(N_emp))
inline Account* AccountRepository::findEmployeeAccount(const std::string& username) {
    if (employees == nullptr) return nullptr;
    for (int i = 0; i < employees->getSize(); ++i) {
        Employee* emp = (*employees)[i];
        if (emp && emp->getAccount().getUsername() == username) {
            return &emp->getAccount();
        }
    }
    return nullptr;
}

// Tìm Account của nhân viên theo số điện thoại (O(N_emp))
inline Account* AccountRepository::findEmployeeAccountByPhone(const std::string& phone) {
    if (employees == nullptr || phone.empty()) return nullptr;
    for (int i = 0; i < employees->getSize(); ++i) {
        Employee* emp = (*employees)[i];
        if (emp && emp->getPhoneNumber() == phone) {
            return &emp->getAccount();
        }
    }
    return nullptr;
}

// Tìm Account của khách hàng theo username (O(N_cust))
inline Account* AccountRepository::findCustomerAccount(const std::string& username) {
    if (customers == nullptr) return nullptr;
    for (int i = 0; i < customers->getSize(); ++i) {
        if ((*customers)[i].getAccount().getUsername() == username) {
            return &(*customers)[i].getAccount();
        }
    }
    return nullptr;
}

// Tìm Account của khách hàng theo số điện thoại (O(N_cust))
inline Account* AccountRepository::findCustomerAccountByPhone(const std::string& phone) {
    if (customers == nullptr || phone.empty()) return nullptr;
    for (int i = 0; i < customers->getSize(); ++i) {
        if ((*customers)[i].getPhoneNumber() == phone) {
            return &(*customers)[i].getAccount();
        }
    }
    return nullptr;
}

// Kiểm tra username đã tồn tại trên toàn hệ thống hay chưa (O(N_emp + N_cust))
inline bool AccountRepository::usernameExists(const std::string& username) const {
    if (employees != nullptr) {
        for (int i = 0; i < employees->getSize(); ++i) {
            if ((*employees)[i] && (*employees)[i]->getAccount().getUsername() == username)
                return true;
        }
    }
    if (customers != nullptr) {
        for (int i = 0; i < customers->getSize(); ++i) {
            if ((*customers)[i].getAccount().getUsername() == username)
                return true;
        }
    }
    return false;
}

// Kiểm tra số điện thoại đã tồn tại trên toàn hệ thống hay chưa (O(N_emp + N_cust))
inline bool AccountRepository::phoneExists(const std::string& phone) const {
    if (phone.empty()) return false;
    if (employees != nullptr) {
        for (int i = 0; i < employees->getSize(); ++i) {
            if ((*employees)[i] && (*employees)[i]->getPhoneNumber() == phone)
                return true;
        }
    }
    if (customers != nullptr) {
        for (int i = 0; i < customers->getSize(); ++i) {
            if ((*customers)[i].getPhoneNumber() == phone)
                return true;
        }
    }
    return false;
}

#endif // ACCOUNTREPOSITORY_H