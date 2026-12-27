/**
 * @file AccountController.cpp
 * @brief Phân hệ quản lý tài khoản, phân quyền người dùng (RBAC) và quản lý bảo hành sản phẩm.
 *
 * Điều phối giữa EmployeeService, CustomerService và WarrantyService để xem/khóa/đổi quyền
 * tài khoản hệ thống cũng như tra cứu điều kiện, lập phiếu và cập nhật tiến độ bảo hành.
 */

#include "AppControllerSupport.h"
using namespace AppControllerHelpers;

// === TÀI KHOẢN & PHÂN QUYỀN ===

// Lấy danh sách toàn bộ tài khoản nhân viên và khách hàng (RBAC: chỉ Quản trị viên)
Vector<AccountItemViewModel> AppController::getAccounts() {
  if (!currentSession.isAuthenticated || !currentSession.isAdmin()) {
    return {};
  }
  Vector<AccountItemViewModel> accounts;
  if (employeeService != nullptr) {
    const Vector<Employee *> &employees = employeeService->getAllEmployees();
    for (int i = 0; i < employees.getSize(); ++i) {
      if (employees[i] != nullptr) {
        accounts.push_back(employeeToAccountViewModel(employees[i]));
      }
    }
  }
  if (customerService != nullptr) {
    const Vector<Customer> &customers = customerService->getAllCustomers();
    for (int i = 0; i < customers.getSize(); ++i) {
      if (employeeService != nullptr &&
          employeeService->getEmployeeByUsername(
              customers[i].getAccount().getUsername()) != nullptr) {
        continue;
      }
      accounts.push_back(customerToAccountViewModel(customers[i]));
    }
  }
  return accounts;
}

// Khóa hoặc mở khóa trạng thái hoạt động của tài khoản (RBAC: chỉ Quản trị viên):
// - Chặn tự khóa tài khoản đang đăng nhập.
// - Tra cứu và cập nhật qua EmployeeService (nhân sự) hoặc CustomerService (khách hàng).
OperationResult
AppController::toggleAccountStatus(const std::string &username) {
  REQUIRE_ADMIN_ROLE();
  if (username == currentSession.username) {
    return OperationResult::Fail("Không thể khóa tài khoản của chính bạn!");
  }

  bool found = false;
  bool newStatus = false;
  std::string err;

  if (employeeService != nullptr) {
    Employee *emp = employeeService->getEmployeeByUsername(username);
    if (emp != nullptr) {
      found = true;
      newStatus = !emp->getAccount().isActive();
      if (!employeeService->setAccountActive(emp->getID(), newStatus, err)) {
        return OperationResult::Fail(
            !err.empty()
                ? err
                : "Lỗi khi cập nhật trạng thái tài khoản vào cơ sở dữ liệu!");
      }
    }
  }

  if (!found && customerService != nullptr) {
    Customer *cust = customerService->getCustomerByUsername(username);
    if (cust != nullptr) {
      found = true;
      newStatus = !cust->getAccount().isActive();
      if (!customerService->setAccountActive(cust->getID(), newStatus, err)) {
        return OperationResult::Fail(
            !err.empty()
                ? err
                : "Lỗi khi cập nhật trạng thái tài khoản vào cơ sở dữ liệu!");
      }
    }
  }

  if (!found) {
    return OperationResult::Fail("Không tìm thấy tài khoản!");
  }

  std::string msg = newStatus ? ("Đã mở khóa tài khoản '" + username + "'")
                              : ("Đã khóa tài khoản '" + username + "'");
  return OperationResult::Ok(msg);
}

// Thay đổi vai trò/chức vụ của tài khoản nhân sự (RBAC: chỉ Quản trị viên):
// - Chặn tự đổi quyền tài khoản đang đăng nhập và không cho chuyển nhân sự thành khách hàng.
// - Khởi tạo lại đối tượng lớp dẫn xuất đa hình (Admin / Warehouse / Sales) và lưu qua EmployeeService.
OperationResult AppController::changeAccountRole(const std::string &username,
                                                 RoleType newRole) {
  REQUIRE_ADMIN_ROLE();
  if (username == currentSession.username) {
    return OperationResult::Fail(
        "Không thể tự đổi quyền tài khoản đang đăng nhập!");
  }
  if (newRole == RoleType::CUSTOMER) {
    return OperationResult::Fail(
        "Không thể chuyển đổi tài khoản nhân sự sang khách hàng!");
  }

  if (employeeService == nullptr) {
    return OperationResult::Fail("Dịch vụ nhân sự chưa sẵn sàng!");
  }

  Employee *emp = employeeService->getEmployeeByUsername(username);
  if (emp == nullptr) {
    return OperationResult::Fail("Không tìm thấy nhân viên có tên đăng nhập '" +
                                 username + "' để đổi quyền!");
  }

  if (emp->getRoleType() == newRole) {
    return OperationResult::Ok("Tài khoản đã có quyền này từ trước.");
  }

  Employee *newEmp = nullptr;
  if (newRole == RoleType::ADMIN) {
    newEmp = new AdminEmployee(
        emp->getID(), emp->getName(), emp->getPhoneNumber(), emp->getEmail(),
        emp->getAddress(), emp->getAccount().getUsername(),
        emp->getAccount().getPasswordHash(), emp->getSalary());
  } else if (newRole == RoleType::WAREHOUSE_EMPLOYEE) {
    newEmp = new WarehouseEmployee(
        emp->getID(), emp->getName(), emp->getPhoneNumber(), emp->getEmail(),
        emp->getAddress(), emp->getAccount().getUsername(),
        emp->getAccount().getPasswordHash(), emp->getSalary());
  } else if (newRole == RoleType::SALE_EMPLOYEE) {
    newEmp = new SalesEmployee(
        emp->getID(), emp->getName(), emp->getPhoneNumber(), emp->getEmail(),
        emp->getAddress(), emp->getAccount().getUsername(),
        emp->getAccount().getPasswordHash(), emp->getSalary());
  } else {
    return OperationResult::Fail("Loại quyền không hợp lệ cho nhân sự!");
  }

  newEmp->getAccount().setID(emp->getAccount().getID());
  newEmp->getAccount().setActive(emp->getAccount().isActive());

  std::string serviceErr;
  if (!employeeService->updateEmployee(newEmp, serviceErr)) {
    delete newEmp;
    return OperationResult::Fail(
        !serviceErr.empty()
            ? serviceErr
            : "Lỗi khi lưu chức vụ nhân viên vào file dữ liệu!");
  }

  return OperationResult::Ok("Đã đổi quyền tài khoản '" + username + "' thành " +
                             roleTypeToString(newRole));
}

// === BẢO HÀNH ===

// Lấy toàn bộ danh sách phiếu bảo hành mới nhất trước (RBAC: Quản trị viên hoặc Nhân viên bán hàng)
Vector<WarrantyItemViewModel> AppController::getWarranties() {
  if (!currentSession.isAuthenticated ||
      !(currentSession.isAdmin() || currentSession.isSales())) {
    return Vector<WarrantyItemViewModel>();
  }
  Vector<WarrantyItemViewModel> result;
  if (warrantyService == nullptr) {
    return result;
  }
  DateTime now = DateTime::fromString(getSimulatedTime());
  const Vector<WarrantyRequest> &requests = warrantyService->getAll();
  result.reserve(static_cast<size_t>(requests.getSize()));
  for (int i = requests.getSize() - 1; i >= 0; --i) {
    result.push_back(
        warrantyToViewModel(requests[i], customerService, warrantyService, now));
  }
  return result;
}

// Lấy danh sách phiếu bảo hành theo khách hàng (RBAC + kiểm tra quyền sở hữu):
// - Khách hàng chỉ được xem các phiếu bảo hành thuộc về chính mình.
// - Quản trị viên và Nhân viên bán hàng được lọc theo customerId hoặc xem toàn bộ khi để trống.
Vector<WarrantyItemViewModel>
AppController::getCustomerWarranties(const std::string &customerId) {
  if (!currentSession.isAuthenticated) {
    return Vector<WarrantyItemViewModel>();
  }

  std::string targetCustomerId;
  bool matchAllIfEmpty = false;

  if (currentSession.isCustomer()) {
    if (currentSession.userId.empty()) {
      return Vector<WarrantyItemViewModel>();
    }
    targetCustomerId = currentSession.userId;
    matchAllIfEmpty = false;
  } else if (currentSession.isAdmin() || currentSession.isSales()) {
    targetCustomerId = trimCopy(customerId);
    matchAllIfEmpty = true;
  } else {
    return Vector<WarrantyItemViewModel>();
  }

  Vector<WarrantyItemViewModel> result;
  if (warrantyService == nullptr) {
    return result;
  }
  DateTime now = DateTime::fromString(getSimulatedTime());
  const Vector<WarrantyRequest> &requests = warrantyService->getAll();
  for (int i = requests.getSize() - 1; i >= 0; --i) {
    if (targetCustomerId.empty()) {
      if (matchAllIfEmpty) {
        result.push_back(warrantyToViewModel(requests[i], customerService,
                                             warrantyService, now));
      }
    } else if (requests[i].getCustomerId() == targetCustomerId) {
      result.push_back(warrantyToViewModel(requests[i], customerService,
                                           warrantyService, now));
    }
  }
  return result;
}

  // Liệt kê các sản phẩm đã mua còn đủ điều kiện lập phiếu bảo hành (RBAC + kiểm tra quyền sở hữu):
  // - Khách hàng chỉ truy vấn sản phẩm của chính mình; Admin/Sales truy vấn theo customerId.
  // - Ủy quyền tính thời hạn và số phiếu đang mở cho WarrantyService theo thời gian mô phỏng.
  Vector<WarrantyEligibleItemViewModel>
  AppController::getEligibleWarrantyItems(const std::string &customerId) {
    if (!currentSession.isAuthenticated) {
      return Vector<WarrantyEligibleItemViewModel>();
    }

    std::string targetCustomerId;
    if (currentSession.isCustomer()) {
      if (currentSession.userId.empty()) {
        return Vector<WarrantyEligibleItemViewModel>();
      }
      targetCustomerId = currentSession.userId;
    } else if (currentSession.isAdmin() || currentSession.isSales()) {
      targetCustomerId = trimCopy(customerId);
    } else {
      return Vector<WarrantyEligibleItemViewModel>();
    }

    if (warrantyService == nullptr) {
      return Vector<WarrantyEligibleItemViewModel>();
    }

    DateTime now = DateTime::fromString(getSimulatedTime());
    Vector<WarrantyService::WarrantyCoverage> coverages =
        warrantyService->listEligibleForCustomer(targetCustomerId, now);

    Vector<WarrantyEligibleItemViewModel> result;
    for (int i = 0; i < coverages.getSize(); ++i) {
      const auto &cov = coverages[i];
      WarrantyEligibleItemViewModel vm;
      vm.orderId = cov.orderId;
      vm.invoiceId = cov.invoiceId;
      vm.phoneId = cov.phoneId;
      vm.phoneName = cov.phoneName;
      vm.quantity = cov.quantity;
      vm.purchaseDate = cov.startDate.toDateString();
      vm.expireDate = cov.expireDate.toDateString();
      vm.remainingDays = calculateCivilDayDiff(now, cov.expireDate);
      vm.active = cov.active;
      vm.openRequests = cov.openRequests;
      result.push_back(vm);
    }
    return result;
  }

  // Tạo yêu cầu bảo hành mới (RBAC + kiểm tra quyền sở hữu):
  // - Yêu cầu đã đăng nhập, chặn Thủ kho; Khách hàng chỉ tạo cho chính mình, Admin/Sales tạo theo req.customerId.
  // - Ủy quyền kiểm tra điều kiện bảo hành và lưu xuống tệp cho WarrantyService.
  OperationResult AppController::createWarranty(
      const CreateWarrantyRequest &req) {
      if (!currentSession.isAuthenticated) {
        return OperationResult::Fail(
            "Vui lòng đăng nhập để thực hiện thao tác này!");
      }
      if (currentSession.isWarehouse()) {
        return OperationResult::Fail(
            "Thủ kho không có quyền tạo phiếu bảo hành!");
      }

        std::string customerId;
        if (currentSession.isCustomer()) {
          if (currentSession.userId.empty()) {
            return OperationResult::Fail(
                "Không xác định được mã khách hàng của phiên đăng nhập!");
          }
          customerId = currentSession.userId;
        } else if (currentSession.isAdmin() || currentSession.isSales()) {
          customerId = trimCopy(req.customerId);
        } else {
          return OperationResult::Fail(
              "Từ chối truy cập: Bạn không có quyền tạo phiếu bảo hành!");
        }

          std::string orderId = trimCopy(req.orderId);
          std::string phoneId = trimCopy(req.phoneId);
          std::string issue = trimCopy(req.issueDescription);

          if (orderId.empty() || phoneId.empty()) {
            return OperationResult::Fail(
                "Vui lòng cung cấp đầy đủ mã đơn hàng và mã sản phẩm!");
          }
            if (issue.empty()) {
              return OperationResult::Fail("Mô tả sự cố không được để trống!");
            }

            if (warrantyService == nullptr) {
              return OperationResult::Fail(
                  "Dịch vụ bảo hành chưa sẵn sàng!");
            }

            DateTime now = DateTime::fromString(getSimulatedTime());
            std::string outId;
            std::string err;

            if (!warrantyService->createRequest(customerId, orderId, phoneId,
                                                issue, now, outId, err)) {
              return OperationResult::Fail(
                  !err.empty() ? err : "Lỗi khi tạo yêu cầu bảo hành!");
            }

            return OperationResult::Ok(
                "Gửi yêu cầu bảo hành thành công! Mã phiếu: " + outId, outId);
            }

            // Cập nhật trạng thái xử lý, ghi chú kỹ thuật và phương án giải quyết phiếu bảo hành
            // (RBAC: chỉ Quản trị viên hoặc Nhân viên bán hàng; xác thực mã định dạng WREQ-ddmmyyyy-000001).
            OperationResult AppController::updateWarrantyStatus(
                const std::string &id, WarrantyStatus status,
                const std::string &technicianNote,
                const std::string &resolution) {
              REQUIRE_ADMIN_OR_SALES_ROLE();

              if (!IdGenerator::isValidId(id, "WREQ", true)) {
                return OperationResult::Fail("Mã yêu cầu bảo hành không đúng "
                                             "định dạng WREQ-ddmmyyyy-000001!");
              }

              if (warrantyService == nullptr) {
                return OperationResult::Fail(
                    "Dịch vụ bảo hành chưa sẵn sàng!");
              }

              DateTime now = DateTime::fromString(getSimulatedTime());
              std::string err;
              if (!warrantyService->updateStatus(id, status, technicianNote,
                                                 resolution, now, err)) {
                return OperationResult::Fail(
                    !err.empty()
                        ? err
                        : "Lỗi khi cập nhật trạng thái phiếu bảo hành!");
              }

              return OperationResult::Ok("Cập nhật tiến độ bảo hành " + id +
                                         " thành công!");
            }
