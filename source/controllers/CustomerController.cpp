/**
 * @file CustomerController.cpp
 * @brief Phân hệ quản lý hồ sơ khách hàng (tra cứu, thêm mới, cập nhật, xóa).
 *
 * Điều phối CustomerService cùng các dịch vụ liên quan (EmployeeService, OrderService,
 * InvoiceService, WarrantyService) để bảo đảm phân quyền RBAC, tính duy nhất của số điện thoại
 * toàn hệ thống và toàn vẹn tham chiếu trước khi xóa khách hàng.
 */

#include "AppControllerSupport.h"
using namespace AppControllerHelpers;

// === KHÁCH HÀNG ===

// Lấy danh sách khách hàng có lọc từ khóa UTF-8 không phân biệt hoa thường (RBAC: Quản trị viên hoặc Bán hàng)
Vector<CustomerItemViewModel>
AppController::getCustomers(const std::string &keyword) {
  if (!currentSession.isAuthenticated ||
      (!currentSession.isAdmin() && !currentSession.isSales()) ||
      customerService == nullptr) {
    return {};
  }
  const Vector<Customer> &customers = customerService->getAllCustomers();
  Vector<CustomerItemViewModel> result;
  result.reserve(static_cast<size_t>(customers.getSize()));
  for (int i = 0; i < customers.getSize(); ++i) {
    CustomerItemViewModel c = customerToViewModel(customers[i]);
    if (!keyword.empty()) {
      if (!Utf8Helper::containsCaseInsensitive(c.fullName, keyword) &&
          !Utf8Helper::containsCaseInsensitive(c.id, keyword) &&
          !Utf8Helper::containsCaseInsensitive(c.phone, keyword)) {
        continue;
      }
    }
    result.push_back(c);
  }
  return result;
}

// Lấy thông tin chi tiết một khách hàng theo mã (RBAC + quyền sở hữu: chặn Thủ kho; Khách hàng chỉ xem hồ sơ của mình)
CustomerItemViewModel AppController::getCustomerById(const std::string &id) {
  if (!currentSession.isAuthenticated || currentSession.isWarehouse() ||
      (currentSession.isCustomer() && currentSession.userId != id) ||
      customerService == nullptr) {
    return CustomerItemViewModel();
  }
  Customer *c = customerService->getCustomerById(id);
  return (c != nullptr) ? customerToViewModel(*c) : CustomerItemViewModel();
}

// Thêm khách hàng mới (RBAC: Quản trị viên hoặc Bán hàng):
// - Kiểm tra SĐT chuẩn 10 số và duy nhất trên cả EmployeeService lẫn CustomerService.
// - Tự sinh mã CUS và ACC mới, sau đó đăng ký xuống tệp qua CustomerService.
OperationResult AppController::addCustomer(const CustomerFormRequest &req) {
  REQUIRE_ADMIN_OR_SALES_ROLE();
  std::string phone = trimCopy(req.phone);
  if (phone.empty() || req.firstName.empty() || req.lastName.empty()) {
    return OperationResult::Fail("Họ, tên và số điện thoại là bắt buộc!");
  }
  if (!isValidPhone(phone)) {
    return OperationResult::Fail("Số điện thoại không hợp lệ! Phải gồm đúng 10 "
                                 "chữ số và bắt đầu bằng 0.");
  }
  if (customerService == nullptr) {
    return OperationResult::Fail("Dịch vụ khách hàng chưa sẵn sàng!");
  }

  if (employeeService != nullptr &&
      employeeService->getEmployeeByPhone(phone) != nullptr) {
    return OperationResult::Fail(
        "Số điện thoại '" + phone +
        "' đã được sử dụng bởi nhân viên khác trong hệ thống!");
  }
  if (customerService->getCustomerByPhone(phone) != nullptr) {
    return OperationResult::Fail("Số điện thoại '" + phone +
                                 "' đã được đăng ký bởi khách hàng khác!");
  }

  std::string customerId;
  std::string idError;
  if (!IdGenerator::nextId("CUS", "",
                           collectModelIds(customerService->getAllCustomers()),
                           customerId, idError)) {
    return OperationResult::Fail(idError);
  }
  std::string accountId;
  if (!IdGenerator::nextId("ACC", "",
                           collectAllAccountIds(employeeService, customerService),
                           accountId, idError)) {
    return OperationResult::Fail(idError);
  }

  const std::string username =
      req.username.empty() ? ("cust_" + phone) : req.username;
  Name name(req.firstName, req.middleName, req.lastName);
  Customer cust(customerId, name, phone, req.email, req.address,
                username, "123456", 0);
  cust.getAccount().setID(accountId);
  std::string serviceErr;
  if (!customerService->registerCustomer(cust, serviceErr)) {
    return OperationResult::Fail(
        !serviceErr.empty() ? serviceErr
                            : "Lỗi khi lưu khách hàng vào file dữ liệu!");
  }

  return OperationResult::Ok("Thêm khách hàng '" + name.getFullName() +
                             "' thành công!");
}

// Cập nhật thông tin khách hàng (RBAC: Quản trị viên hoặc Bán hàng):
// - Kiểm tra SĐT hợp lệ và không trùng với nhân viên hay khách hàng khác.
// - Giữ nguyên tài khoản, mã băm mật khẩu, trạng thái hoạt động và điểm tích lũy hiện có.
OperationResult AppController::updateCustomer(const CustomerFormRequest &req) {
  REQUIRE_ADMIN_OR_SALES_ROLE();
  std::string phone = trimCopy(req.phone);
  if (!IdGenerator::isValidId(req.id, "CUS") || phone.empty()) {
    return OperationResult::Fail("Thông tin khách hàng không hợp lệ!");
  }
  if (!isValidPhone(phone)) {
    return OperationResult::Fail("Số điện thoại không hợp lệ! Phải gồm đúng 10 "
                                 "chữ số và bắt đầu bằng 0.");
  }
  if (customerService == nullptr) {
    return OperationResult::Fail("Dịch vụ khách hàng chưa sẵn sàng!");
  }

  if (employeeService != nullptr &&
      employeeService->getEmployeeByPhone(phone) != nullptr) {
    return OperationResult::Fail(
        "Số điện thoại '" + phone +
        "' đã được sử dụng bởi nhân viên khác trong hệ thống!");
  }
  Customer *matchCust = customerService->getCustomerByPhone(phone);
  if (matchCust != nullptr && matchCust->getID() != req.id) {
    return OperationResult::Fail("Số điện thoại '" + phone +
                                 "' đã được đăng ký cho khách hàng khác!");
  }

  Customer *existing = customerService->getCustomerById(req.id);
  if (existing == nullptr) {
    return OperationResult::Fail("Không tìm thấy khách hàng!");
  }

  Name name(req.firstName, req.middleName, req.lastName);
  Customer updated(req.id, name, phone, req.email, req.address,
                   existing->getAccount().getUsername(),
                   existing->getAccount().getPasswordHash(),
                   existing->getPoints());
  updated.getAccount().setID(existing->getAccount().getID());
  updated.getAccount().setActive(existing->getAccount().isActive());
  std::string serviceErr;
  if (!customerService->updateCustomer(updated, serviceErr)) {
    return OperationResult::Fail(
        !serviceErr.empty()
            ? serviceErr
            : "Lỗi khi cập nhật khách hàng vào file dữ liệu!");
  }

  return OperationResult::Ok("Cập nhật thông tin khách hàng thành công!");
}

// Xóa khách hàng (RBAC: chỉ Quản trị viên):
// - Kiểm tra toàn vẹn tham chiếu trên OrderService, InvoiceService và WarrantyService;
//   chặn xóa nếu khách hàng đã phát sinh đơn hàng, hóa đơn hoặc phiếu bảo hành.
OperationResult AppController::deleteCustomer(const std::string &id) {
  REQUIRE_ADMIN_ROLE();
  if (!IdGenerator::isValidId(id, "CUS")) {
    return OperationResult::Fail(
        "Mã khách hàng không đúng định dạng CUS-000001!");
  }
  if (customerService == nullptr) {
    return OperationResult::Fail("Dịch vụ khách hàng chưa sẵn sàng!");
  }

  if (orderService != nullptr) {
    const Vector<Order> &orders = orderService->getAllOrders();
    for (int i = 0; i < orders.getSize(); ++i) {
      if (orders[i].getCustomerId() == id) {
        return OperationResult::Fail(
            "Không thể xóa khách hàng đang được tham chiếu trong đơn hàng (" +
            orders[i].getID() + ")!");
      }
    }
  }
  if (invoiceService != nullptr) {
    const Vector<Invoice> &invoices = invoiceService->getAll();
    for (int i = 0; i < invoices.getSize(); ++i) {
      if (invoices[i].getCustomerId() == id) {
        return OperationResult::Fail(
            "Không thể xóa khách hàng đang được tham chiếu trong hóa đơn (" +
            invoices[i].getID() + ")!");
      }
    }
  }
  if (warrantyService != nullptr) {
    const Vector<WarrantyRequest> &warranties = warrantyService->getAll();
    for (int i = 0; i < warranties.getSize(); ++i) {
      if (warranties[i].getCustomerId() == id) {
        return OperationResult::Fail("Không thể xóa khách hàng đang được tham "
                                     "chiếu trong yêu cầu bảo hành (" +
                                     warranties[i].getId() + ")!");
      }
    }
  }

  Customer *existing = customerService->getCustomerById(id);
  if (existing == nullptr) {
    return OperationResult::Fail("Không tìm thấy khách hàng để xóa!");
  }
  const std::string name = existing->getName().getFullName();

  std::string serviceErr;
  if (!customerService->deleteCustomer(id, serviceErr)) {
    return OperationResult::Fail(
        !serviceErr.empty() ? serviceErr
                            : "Lỗi khi xóa khách hàng khỏi file dữ liệu!");
  }

  return OperationResult::Ok("Đã xóa khách hàng '" + name + "'!");
}
