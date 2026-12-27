/**
 * @file EmployeeController.cpp
 * @brief Phân hệ quản lý nhân sự (tra cứu, thêm mới/thăng cấp tài khoản, cập nhật, xóa nhân viên).
 *
 * Phối hợp EmployeeService, CustomerService, InvoiceService và SupplierService để quản lý
 * các lớp nhân viên đa hình (Admin, Bán hàng, Thủ kho), bảo đảm giao dịch đa tệp khi chuyển đổi
 * tài khoản và toàn vẹn tham chiếu chứng từ khi xóa.
 */

#include "AppControllerSupport.h"
using namespace AppControllerHelpers;

// === NHÂN VIÊN ===

// Lấy danh sách toàn bộ nhân viên có lọc từ khóa UTF-8 không phân biệt hoa thường (RBAC: chỉ Quản trị viên)
Vector<EmployeeItemViewModel> AppController::getEmployees(const std::string& keyword) {
    if (!currentSession.isAuthenticated || !currentSession.isAdmin() ||
        employeeService == nullptr) {
        return {};
    }
    const Vector<Employee*>& emps = employeeService->getAllEmployees();
    Vector<EmployeeItemViewModel> result;
    result.reserve(static_cast<size_t>(emps.getSize()));
    for (int i = 0; i < emps.getSize(); ++i) {
        if (emps[i] == nullptr) continue;
        EmployeeItemViewModel e = employeeToViewModel(emps[i]);
        if (!keyword.empty()) {
            if (!Utf8Helper::containsCaseInsensitive(e.fullName, keyword) &&
                !Utf8Helper::containsCaseInsensitive(e.id, keyword) &&
                !Utf8Helper::containsCaseInsensitive(e.phone, keyword)) {
                continue;
            }
        }
        result.push_back(e);
    }
    return result;
}

// Lấy chi tiết nhân viên theo mã (RBAC + quyền sở hữu: Quản trị viên xem tất cả, nhân viên chỉ xem chính mình)
EmployeeItemViewModel AppController::getEmployeeById(const std::string& id) {
    if (!currentSession.isAuthenticated || (!currentSession.isAdmin() && currentSession.userId != id) ||
        employeeService == nullptr) {
        return EmployeeItemViewModel();
    }
    Employee* e = employeeService->getEmployeeById(id);
    return (e != nullptr) ? employeeToViewModel(e) : EmployeeItemViewModel();
}

// Thêm nhân viên mới hoặc cấp quyền nhân sự cho tài khoản đã đăng ký (RBAC: chỉ Quản trị viên):
// - Luồng 1 (chỉ nhập username + role): nếu đã là nhân viên thì đổi quyền; nếu đang là khách hàng thì
//   bọc FileTransaction 2 tệp (Employee.txt + Customers.txt) để thêm nhân viên đa hình và gỡ khỏi
//   bảng khách hàng nguyên tử, giữ ràng buộc duy nhất username/SĐT.
// - Luồng 2 (nhập đầy đủ biểu mẫu): kiểm tra trùng username/SĐT toàn hệ thống, tự sinh mã EMP/ACC và lưu.
OperationResult AppController::addEmployee(const EmployeeFormRequest& req) {
    REQUIRE_ADMIN_ROLE();
    std::string targetUsername = trimCopy(req.username);
    if (targetUsername.empty()) {
        return OperationResult::Fail("Vui lòng chọn tài khoản cần cấp quyền nhân viên!");
    }
    if (employeeService == nullptr) {
        return OperationResult::Fail("Dịch vụ nhân sự chưa sẵn sàng!");
    }

    // 1. Nếu chỉ truyền username + role (luồng: Tìm tài khoản đã tạo -> Phân quyền thành nhân viên)
    if (req.firstName.empty() && req.lastName.empty()) {
        // Kiểm tra nếu tài khoản đã là nhân viên thì đổi role luôn
        if (Employee* existingEmp = employeeService->getEmployeeByUsername(targetUsername)) {
            if (existingEmp->getRoleType() == req.role) {
                return OperationResult::Fail("Tài khoản '" + targetUsername + "' đã là nhân viên với chức vụ " + roleTypeToString(req.role) + "!");
            }
            return changeAccountRole(targetUsername, req.role);
        }

        // Tìm tài khoản đã đăng ký (đang ở danh sách Khách hàng / Tài khoản hệ thống)
        Customer* existingCust = (customerService != nullptr)
                                     ? customerService->getCustomerByUsername(targetUsername)
                                     : nullptr;
        if (existingCust == nullptr) {
            return OperationResult::Fail("Không tìm thấy tài khoản '" + targetUsername + "' trong hệ thống! Vui lòng tạo tài khoản trước khi cấp quyền.");
        }

        std::string firstName = existingCust->getName().firstName;
        std::string middleName = existingCust->getName().middleName;
        std::string lastName = existingCust->getName().lastName;
        if (firstName.empty() && lastName.empty()) {
            firstName = targetUsername;
        }
        std::string phone = existingCust->getPhoneNumber();
        std::string email = existingCust->getEmail();
        std::string address = existingCust->getAddress();
        std::string passCred = existingCust->getAccount().getPasswordHash();
        std::string accountId = existingCust->getAccount().getID();
        bool isActive = existingCust->getAccount().isActive();
        std::string oldCustId = existingCust->getID();

        Vector<std::string> empIds = collectPtrIds(employeeService->getAllEmployees());
        std::string employeeId;
        std::string idError;
        if (!IdGenerator::nextId("EMP", "", empIds, employeeId, idError)) {
            return OperationResult::Fail(idError);
        }

        if (!IdGenerator::isValidId(accountId, "ACC")) {
            if (!IdGenerator::nextId("ACC", "",
                                     collectAllAccountIds(employeeService, customerService),
                                     accountId, idError)) {
                return OperationResult::Fail(idError);
            }
        }

        double defaultSalary = (req.salary > 0)
                                   ? req.salary
                                   : (req.role == RoleType::ADMIN
                                          ? 15000000.0
                                          : (req.role == RoleType::SALE_EMPLOYEE ? 8000000.0 : 7500000.0));

        Name name(firstName, middleName, lastName);
        Employee* emp = nullptr;
        if (req.role == RoleType::ADMIN) {
            emp = new AdminEmployee(employeeId, name, phone, email, address, targetUsername, passCred, defaultSalary);
        } else if (req.role == RoleType::WAREHOUSE_EMPLOYEE) {
            emp = new WarehouseEmployee(employeeId, name, phone, email, address, targetUsername, passCred, defaultSalary);
        } else {
            emp = new SalesEmployee(employeeId, name, phone, email, address, targetUsername, passCred, defaultSalary);
        }
        emp->getAccount().setID(accountId);
        emp->getAccount().setActive(isActive);

        // Bọc giao dịch đa tệp (Employee.txt + Customers.txt) khi thăng cấp tài khoản
        FileTransaction tx;
        tx.addParticipant(employeeService->getRepository().getFilePath());
        if (!oldCustId.empty() && customerService != nullptr) {
            tx.addParticipant(customerService->getRepository().getFilePath());
        }
        tx.onRollback([this]() {
            if (this->employeeService != nullptr) this->employeeService->reload();
            if (this->customerService != nullptr) this->customerService->reload();
        });
        if (!tx.begin()) {
            delete emp;
            return OperationResult::Fail("Không thể khởi tạo giao dịch cấp quyền nhân viên!");
        }

        std::string serviceErr;
        if (!employeeService->addEmployee(emp, serviceErr)) {
            delete emp;
            tx.rollback();
            return OperationResult::Fail(!serviceErr.empty() ? serviceErr : "Lỗi khi lưu phân quyền nhân viên vào file dữ liệu!");
        }

        // Gỡ bản ghi khỏi bảng Khách hàng để đảm bảo ràng buộc 1 SĐT/username không trùng ở cả 2 tệp
        if (!oldCustId.empty() && customerService != nullptr) {
            std::string custDelErr;
            if (!customerService->deleteCustomer(oldCustId, custDelErr)) {
                tx.rollback();
                return OperationResult::Fail(
                    !custDelErr.empty()
                        ? ("Không thể chuyển đổi tài khoản khách hàng sang nhân viên: " + custDelErr)
                        : "Không thể chuyển đổi tài khoản khách hàng đã có lịch sử giao dịch sang nhân viên!");
            }
        }

        if (!tx.commit()) {
            tx.rollback();
            return OperationResult::Fail("Lỗi khi xác nhận giao dịch cấp quyền nhân viên!");
        }

        return OperationResult::Ok("Đã cấp quyền '" + roleTypeToString(req.role) + "' cho tài khoản '" + targetUsername + "' (" + name.getFullName() + ") thành công!");
    }

    std::string empPhone = trimCopy(req.phone);
    if (req.firstName.empty() || req.lastName.empty() || targetUsername.empty() || empPhone.empty()) {
        return OperationResult::Fail("Họ tên, tên đăng nhập và số điện thoại không được để trống!");
    }
    if (!isValidPhone(empPhone)) {
        return OperationResult::Fail("Số điện thoại không hợp lệ! Phải gồm đúng 10 chữ số và bắt đầu bằng 0.");
    }

    if (employeeService->getEmployeeByUsername(targetUsername) != nullptr) {
        return OperationResult::Fail("Tên đăng nhập '" + targetUsername + "' đã tồn tại!");
    }
    if (customerService != nullptr && customerService->getCustomerByUsername(targetUsername) != nullptr) {
        return OperationResult::Fail("Tên đăng nhập '" + targetUsername + "' đã tồn tại trong danh sách khách hàng!");
    }
    if (employeeService->getEmployeeByPhone(empPhone) != nullptr) {
        return OperationResult::Fail("Số điện thoại '" + empPhone + "' đã được sử dụng bởi nhân viên khác!");
    }
    if (customerService != nullptr && customerService->getCustomerByPhone(empPhone) != nullptr) {
        return OperationResult::Fail("Số điện thoại '" + empPhone + "' đã được đăng ký bởi khách hàng khác!");
    }

    std::string employeeId;
    std::string idError;
    if (!IdGenerator::nextId("EMP", "",
                             collectPtrIds(employeeService->getAllEmployees()),
                             employeeId, idError)) {
        return OperationResult::Fail(idError);
    }
    std::string accountId;
    if (!IdGenerator::nextId("ACC", "",
                             collectAllAccountIds(employeeService, customerService),
                             accountId, idError)) {
        return OperationResult::Fail(idError);
    }

    Name name(req.firstName, req.middleName, req.lastName);
    Employee* emp = nullptr;
    if (req.role == RoleType::ADMIN) {
        emp = new AdminEmployee(employeeId, name, empPhone, req.email, req.address, targetUsername, "123456", req.salary);
    } else if (req.role == RoleType::WAREHOUSE_EMPLOYEE) {
        emp = new WarehouseEmployee(employeeId, name, empPhone, req.email, req.address, targetUsername, "123456", req.salary);
    } else {
        emp = new SalesEmployee(employeeId, name, empPhone, req.email, req.address, targetUsername, "123456", req.salary);
    }
    emp->getAccount().setID(accountId);
    std::string serviceErr;
    if (!employeeService->addEmployee(emp, serviceErr)) {
        delete emp;
        return OperationResult::Fail(!serviceErr.empty() ? serviceErr : "Lỗi khi lưu nhân viên vào file dữ liệu!");
    }

    return OperationResult::Ok("Thêm nhân viên '" + name.getFullName() + "' thành công!");
}

// Cập nhật hồ sơ, mức lương và chức vụ nhân viên (RBAC: chỉ Quản trị viên):
// - Kiểm tra SĐT duy nhất toàn hệ thống và tái tạo đúng lớp dẫn xuất đa hình theo vai trò mới.
OperationResult AppController::updateEmployee(const EmployeeFormRequest& req) {
    REQUIRE_ADMIN_ROLE();
    std::string empPhone = trimCopy(req.phone);
    if (!IdGenerator::isValidId(req.id, "EMP") || empPhone.empty()) {
        return OperationResult::Fail("Mã nhân viên và số điện thoại không hợp lệ!");
    }
    if (!isValidPhone(empPhone)) {
        return OperationResult::Fail("Số điện thoại không hợp lệ! Phải gồm đúng 10 chữ số và bắt đầu bằng 0.");
    }
    if (employeeService == nullptr) {
        return OperationResult::Fail("Dịch vụ nhân sự chưa sẵn sàng!");
    }

    Employee* matchEmp = employeeService->getEmployeeByPhone(empPhone);
    if (matchEmp != nullptr && matchEmp->getID() != req.id) {
        return OperationResult::Fail("Số điện thoại '" + empPhone + "' đã thuộc về nhân viên khác!");
    }
    if (customerService != nullptr && customerService->getCustomerByPhone(empPhone) != nullptr) {
        return OperationResult::Fail("Số điện thoại '" + empPhone + "' đã được đăng ký bởi khách hàng trong hệ thống!");
    }

    Employee* existing = employeeService->getEmployeeById(req.id);
    if (existing == nullptr) {
        return OperationResult::Fail("Không tìm thấy nhân viên!");
    }

    Name name(req.firstName, req.middleName, req.lastName);
    Employee* updated = nullptr;
    if (req.role == RoleType::ADMIN) {
        updated = new AdminEmployee(req.id, name, empPhone, req.email, req.address,
                                    existing->getAccount().getUsername(),
                                    existing->getAccount().getPasswordHash(), req.salary);
    } else if (req.role == RoleType::WAREHOUSE_EMPLOYEE) {
        updated = new WarehouseEmployee(req.id, name, empPhone, req.email, req.address,
                                        existing->getAccount().getUsername(),
                                        existing->getAccount().getPasswordHash(), req.salary);
    } else {
        updated = new SalesEmployee(req.id, name, empPhone, req.email, req.address,
                                    existing->getAccount().getUsername(),
                                    existing->getAccount().getPasswordHash(), req.salary);
    }
    updated->getAccount().setID(existing->getAccount().getID());
    updated->getAccount().setActive(existing->getAccount().isActive());
    std::string serviceErr;
    if (!employeeService->updateEmployee(updated, serviceErr)) {
        delete updated;
        return OperationResult::Fail(!serviceErr.empty() ? serviceErr : "Lỗi khi cập nhật nhân viên vào file dữ liệu!");
    }

    return OperationResult::Ok("Cập nhật thông tin nhân viên thành công!");
}

// Xóa nhân viên (RBAC: chỉ Quản trị viên):
// - Chặn tự xóa tài khoản đang đăng nhập.
// - Kiểm tra toàn vẹn tham chiếu trên InvoiceService (hóa đơn) và SupplierService (phiếu nhập) trước khi xóa.
OperationResult AppController::deleteEmployee(const std::string& id) {
    REQUIRE_ADMIN_ROLE();
    if (!IdGenerator::isValidId(id, "EMP")) {
        return OperationResult::Fail("Mã nhân viên không đúng định dạng EMP-000001!");
    }
    if (id == currentSession.userId) {
        return OperationResult::Fail("Không thể xóa tài khoản của chính bạn đang đăng nhập!");
    }
    if (employeeService == nullptr) {
        return OperationResult::Fail("Dịch vụ nhân sự chưa sẵn sàng!");
    }

    if (invoiceService != nullptr) {
        const Vector<Invoice>& invoices = invoiceService->getAll();
        for (int i = 0; i < invoices.getSize(); ++i) {
            if (invoices[i].getEmployeeId() == id) {
                return OperationResult::Fail("Không thể xóa nhân viên đang được tham chiếu trong hóa đơn (" + invoices[i].getID() + ")!");
            }
        }
    }
    if (supplierService != nullptr) {
        const Vector<ImportReceipt>& receipts = supplierService->getAllReceipts();
        for (int i = 0; i < receipts.getSize(); ++i) {
            if (receipts[i].getEmployeeId() == id) {
                return OperationResult::Fail("Không thể xóa nhân viên đang được tham chiếu trong phiếu nhập (" + receipts[i].getID() + ")!");
            }
        }
    }

    Employee* existing = employeeService->getEmployeeById(id);
    if (existing == nullptr) {
        return OperationResult::Fail("Không tìm thấy nhân viên!");
    }
    const std::string name = existing->getName().getFullName();

    std::string serviceErr;
    if (!employeeService->deleteEmployee(id, serviceErr)) {
        return OperationResult::Fail(!serviceErr.empty() ? serviceErr : "Lỗi khi xóa nhân viên khỏi file dữ liệu!");
    }

    return OperationResult::Ok("Đã xóa nhân viên '" + name + "'!");
}
