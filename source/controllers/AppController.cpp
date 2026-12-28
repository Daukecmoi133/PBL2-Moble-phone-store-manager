/**
 * @file AppController.cpp
 * @brief Khởi tạo AppController và xử lý các nghiệp vụ nền tảng: xác thực tài khoản,
 *        quản lý phiên đăng nhập, hồ sơ cá nhân và điều khiển thời gian mô phỏng.
 */

#include "AppControllerSupport.h"
using namespace AppControllerHelpers;

// Khởi tạo AppController:
// 1. Quét và khôi phục các giao dịch file dở dang (nếu chương trình trước đó bị ngắt đột ngột).
// 2. Nạp cấu hình cửa hàng, dữ liệu marketing, mô tả sản phẩm và gắn DiscountService vào OrderService.
// 3. Tự động chuyển đổi mật khẩu dạng cũ sang mã băm PBKDF2 cho cả nhân viên và khách hàng.
AppController::AppController(PhoneService *ps, OrderService *os,
                             CustomerService *cs, EmployeeService *es,
                             InvoiceService *is, SupplierService *ss,
                             DiscountService *ds, ReportService *rs,
                             AuthService *as, WarrantyService *ws)
    : phoneService(ps), orderService(os), customerService(cs),
      employeeService(es), invoiceService(is), supplierService(ss),
      discountService(ds), reportService(rs), authService(as),
      warrantyService(ws) {
  // Quét và khôi phục các giao dịch file dở dang nếu xảy ra sự cố trước đó
  std::string dataDir = PathHelper::resolveDataPath("data");
  FileTransaction::recoverPendingTransactions(dataDir);

  // Nạp dữ liệu cấu hình cửa hàng, marketing và mô tả sản phẩm
  marketingRepo.loadFromFile();
  descriptionRepo.loadFromFile();
  storeSettingsRepo.loadFromFile();
  if (orderService != nullptr && discountService != nullptr) {
    orderService->setDiscountService(discountService);
  }

  // Chuyển đổi an toàn mật khẩu cũ sang hash PBKDF2 (không làm mất tài khoản
  // hay đổi mật khẩu)
  if (employeeService != nullptr) {
    int empMigrated = 0;
    std::string err;
    employeeService->migrateLegacyCredentials(empMigrated, err);
  }
  if (customerService != nullptr) {
    int custMigrated = 0;
    std::string err;
    customerService->migrateLegacyCredentials(custMigrated, err);
  }
}

// Tính bản đồ số lượng đang được giữ chỗ theo từng mã sản phẩm (từ các đơn hàng chưa trừ kho)
HashTable<std::string, int> AppController::computeReservedStockMap() const {
  if (orderService == nullptr) {
    return {};
  }
  return orderService->getReservedStockMap();
}

// Tính số lượng đang bị giữ chỗ cho một mã sản phẩm cụ thể
int AppController::computeReservedStockForPhone(const std::string &phoneId) const {
  if (orderService == nullptr || phoneId.empty()) {
    return 0;
  }
  return orderService->getReservedStockForPhone(phoneId);
}

// === QUY TẮC MẬT KHẨU DÙNG CHUNG (ĐĂNG KÝ / ĐỔI MẬT KHẨU / KHÔI PHỤC MẬT KHẨU) ===

AppController::PasswordRuleStatus
AppController::evaluatePasswordRules(const std::string &password) {
  PasswordRuleStatus status;
  const size_t n = password.size();

  for (size_t i = 0; i < n;) {
    const unsigned char b0 = static_cast<unsigned char>(password[i]);
    uint32_t cp = b0;
    size_t step = 1;

    if (b0 < 0x80u) {
      cp = b0;
      step = 1;
    } else if ((b0 & 0xE0u) == 0xC0u && i + 1 < n &&
               (static_cast<unsigned char>(password[i + 1]) & 0xC0u) == 0x80u) {
      cp = (static_cast<uint32_t>(b0 & 0x1Fu) << 6) |
           static_cast<uint32_t>(static_cast<unsigned char>(password[i + 1]) & 0x3Fu);
      step = 2;
    } else if ((b0 & 0xF0u) == 0xE0u && i + 2 < n &&
               (static_cast<unsigned char>(password[i + 1]) & 0xC0u) == 0x80u &&
               (static_cast<unsigned char>(password[i + 2]) & 0xC0u) == 0x80u) {
      cp = (static_cast<uint32_t>(b0 & 0x0Fu) << 12) |
           (static_cast<uint32_t>(static_cast<unsigned char>(password[i + 1]) & 0x3Fu) << 6) |
           static_cast<uint32_t>(static_cast<unsigned char>(password[i + 2]) & 0x3Fu);
      step = 3;
    } else if ((b0 & 0xF8u) == 0xF0u && i + 3 < n &&
               (static_cast<unsigned char>(password[i + 1]) & 0xC0u) == 0x80u &&
               (static_cast<unsigned char>(password[i + 2]) & 0xC0u) == 0x80u &&
               (static_cast<unsigned char>(password[i + 3]) & 0xC0u) == 0x80u) {
      cp = (static_cast<uint32_t>(b0 & 0x07u) << 18) |
           (static_cast<uint32_t>(static_cast<unsigned char>(password[i + 1]) & 0x3Fu) << 12) |
           (static_cast<uint32_t>(static_cast<unsigned char>(password[i + 2]) & 0x3Fu) << 6) |
           static_cast<uint32_t>(static_cast<unsigned char>(password[i + 3]) & 0x3Fu);
      step = 4;
    }

    ++status.charCount;
    i += step;

    if (cp == ' ' || cp == '\t' || cp == '\r' || cp == '\n' ||
        cp == '\v' || cp == '\f' || cp == 0x00A0u) {
      status.hasSpace = true;
    } else if (cp >= 'a' && cp <= 'z') {
      status.hasLower = true;
    } else if (cp >= 'A' && cp <= 'Z') {
      status.hasUpper = true;
    } else if (cp >= '0' && cp <= '9') {
      status.hasDigit = true;
    } else if (cp >= 0x21u && cp <= 0x7Eu) {
      status.hasSpecial = true;
    }
  }

  status.lengthValid = (status.charCount >= MIN_PASSWORD_LENGTH &&
                        status.charCount <= MAX_PASSWORD_LENGTH);
  status.complexityValid = (status.hasLower && status.hasUpper &&
                            status.hasDigit && status.hasSpecial);
  status.noSpaceValid = (!password.empty() && !status.hasSpace);
  return status;
}

bool AppController::validatePassword(const std::string &password,
                                     std::string &errorMessage) {
  if (password.empty()) {
    errorMessage = "Mật khẩu không được để trống!";
    return false;
  }
  const PasswordRuleStatus st = evaluatePasswordRules(password);
  if (!st.noSpaceValid) {
    errorMessage = "Mật khẩu không được chứa dấu cách!";
    return false;
  }
  if (!st.lengthValid) {
    errorMessage = "Mật khẩu phải có số kí tự từ 8 đến 20 kí tự!";
    return false;
  }
  if (!st.complexityValid) {
    errorMessage = "Mật khẩu phải có tối thiểu 1 kí tự thường, 1 kí tự hoa, "
                   "1 kí tự số và 1 kí tự đặc biệt!";
    return false;
  }
  return true;
}

// === XÁC THỰC & PHIÊN LÀM VIỆC ===

// Đăng nhập hệ thống (công khai):
// - Chống dò mật khẩu (brute-force): sai 5 lần liên tiếp sẽ khóa tạm tài khoản 5 phút (300 giây).
// - Hỗ trợ đăng nhập bằng tên đăng nhập hoặc số điện thoại trên EmployeeService và CustomerService.
// - Tự động nâng cấp mật khẩu plaintext cũ sang mã băm PBKDF2 ngay khi đăng nhập hợp lệ.
LoginResponse AppController::login(const LoginRequest &request) {
  LoginResponse response;

  const std::string username = trimCopy(request.username);
  if (username.empty() || request.password.empty()) {
    response.result =
        OperationResult::Fail("Tên đăng nhập và mật khẩu không được để trống!");
    return response;
  }

  // 0. Kiểm tra lỗi I/O đọc dữ liệu trước khi kiểm tra khóa đăng nhập
  if ((employeeService != nullptr && employeeService->hasLoadError()) ||
      (customerService != nullptr && customerService->hasLoadError())) {
    response.result =
        OperationResult::Fail("Lỗi đọc dữ liệu tài khoản từ tệp tin!");
    return response;
  }

  // 1. Tra cứu tài khoản một lần để chuẩn hóa throttleKey theo ID gốc
  //    (chặn lách khóa tạm thời bằng cách đổi giữa username và số điện thoại)
  Employee *emp = nullptr;
  if (employeeService != nullptr) {
    emp = employeeService->getEmployeeByUsername(username);
    if (emp == nullptr) {
      emp = employeeService->getEmployeeByPhone(username); // Khóa số điện thoại
    }
  }
  Customer *cust = nullptr;
  if (emp == nullptr && customerService != nullptr) {
    cust = customerService->getCustomerByUsername(username);
    if (cust == nullptr) {
      cust = customerService->getCustomerByPhone(username); // Khóa số điện thoại
    }
  }

  std::string throttleKey;
  if (emp != nullptr) {
    throttleKey = "emp:" + emp->getID();
  } else if (cust != nullptr) {
    throttleKey = "cust:" + cust->getID();
  } else {
    throttleKey = "raw:" + StringHelper::toLower(username);
  }

  // 2. Kiểm tra khóa tạm thời do đăng nhập sai liên tiếp (tối đa 5 lần, khóa 5 phút)
  const auto nowSteady = std::chrono::steady_clock::now();
  if (LoginThrottleState *st = loginAttempts.find(throttleKey)) {
    if (st->lockUntil > nowSteady) {
      const long long remainSec = std::chrono::duration_cast<std::chrono::seconds>(
                                      st->lockUntil - nowSteady)
                                      .count() +
                                  1;
      response.result = OperationResult::Fail(
          "Tài khoản tạm thời bị khóa do đăng nhập sai quá " +
          std::to_string(MAX_LOGIN_ATTEMPTS) + " lần liên tiếp. Vui lòng thử lại sau " +
          std::to_string(remainSec) + " giây!");
      return response;
    }
    if (st->failedCount >= MAX_LOGIN_ATTEMPTS) {
      st->failedCount = 0;
      st->lockUntil = {};
    }
  }

  auto recordLoginFailure = [&](const std::string &baseMsg) {
    LoginThrottleState st;
    if (LoginThrottleState *existing = loginAttempts.find(throttleKey)) {
      st = *existing;
    }
    st.failedCount += 1;
    if (st.failedCount >= MAX_LOGIN_ATTEMPTS) {
      st.lockUntil =
          std::chrono::steady_clock::now() + std::chrono::seconds(LOGIN_LOCKOUT_SECONDS);
      loginAttempts.insert(throttleKey, st);
      return OperationResult::Fail(
          baseMsg + " Bạn đã nhập sai " + std::to_string(MAX_LOGIN_ATTEMPTS) +
          " lần liên tiếp — tài khoản tạm khóa trong 5 phút!");
    }
    loginAttempts.insert(throttleKey, st);
    return OperationResult::Fail(
        baseMsg + " (Còn " + std::to_string(MAX_LOGIN_ATTEMPTS - st.failedCount) +
        " lần thử)");
  };

  auto clearLoginFailure = [&]() { loginAttempts.remove(throttleKey); };

  // 3. Xác thực tài khoản nhân viên từ nguồn lưu trữ chính thức (Employee.txt)
  if (emp != nullptr) {
    if (!emp->getAccount().isActive()) {
      response.result = OperationResult::Fail("Tài khoản đã bị vô hiệu hóa!");
      return response;
    }
    if (!emp->getAccount().verifyPassword(request.password)) {
      response.result = recordLoginFailure("Mật khẩu không chính xác!");
      return response;
    }
    clearLoginFailure();
    // Nâng cấp an toàn legacy plaintext sang hash nếu chưa băm
    if (!emp->getAccount().isPasswordHashed()) {
      std::string newHash = PasswordHasher::hash(request.password);
      std::string err;
      employeeService->setPasswordCredential(emp->getID(), newHash, err);
    }

    currentSession.userId = emp->getID();
    currentSession.username = emp->getAccount().getUsername();
    currentSession.fullName = emp->getName().getFullName();
    currentSession.role = emp->getRoleType();
    currentSession.roleName = roleTypeToString(emp->getRoleType());
    currentSession.phone = emp->getPhoneNumber();
    currentSession.email = emp->getEmail();
    currentSession.address = emp->getAddress();
    currentSession.isAuthenticated = true;

    response.result = OperationResult::Ok("Đăng nhập thành công! Chào mừng " +
                                          emp->getName().getFullName());
    response.session = currentSession;
    return response;
  }

  // 4. Xác thực tài khoản khách hàng từ nguồn lưu trữ chính thức (Customers.txt)
  if (cust != nullptr) {
    if (!cust->getAccount().isActive()) {
      response.result = OperationResult::Fail("Tài khoản đã bị vô hiệu hóa!");
      return response;
    }
    if (!cust->getAccount().verifyPassword(request.password)) {
      response.result = recordLoginFailure("Mật khẩu không chính xác!");
      return response;
    }
    clearLoginFailure();
    // Nâng cấp an toàn legacy plaintext sang hash nếu chưa băm
    if (!cust->getAccount().isPasswordHashed()) {
      std::string newHash = PasswordHasher::hash(request.password);
      std::string err;
      customerService->setPasswordCredential(cust->getID(), newHash, err);
    }

    currentSession.userId = cust->getID();
    currentSession.username = cust->getAccount().getUsername();
    currentSession.fullName = cust->getName().getFullName();
    currentSession.role = RoleType::CUSTOMER;
    currentSession.roleName = "Khách hàng";
    currentSession.phone = cust->getPhoneNumber();
    currentSession.email = cust->getEmail();
    currentSession.address = cust->getAddress();
    currentSession.isAuthenticated = true;

    response.result = OperationResult::Ok("Đăng nhập thành công! Chào mừng " +
                                          cust->getName().getFullName());
    response.session = currentSession;
    return response;
  }

  response.result =
      recordLoginFailure("Tài khoản không tồn tại hoặc đã bị khóa!");
  return response;
}

// Đăng ký tài khoản khách hàng mới (công khai):
// - Kiểm tra định dạng SĐT (10 số bắt đầu bằng 0), email và bộ quy tắc mật khẩu đăng ký
//   (8-20 kí tự, tối thiểu 1 chữ thường, 1 chữ hoa, 1 chữ số, 1 kí tự đặc biệt, không có dấu cách).
// - Đảm bảo ràng buộc duy nhất toàn hệ thống cho tên đăng nhập và số điện thoại trên cả 2 tệp nhân sự & khách hàng.
// - Tự sinh mã CUS / ACC mới và lưu qua CustomerService.
OperationResult AppController::registerCustomer(const std::string &rawUsername,
                                                const std::string &password,
                                                const std::string &rawFullName,
                                                const std::string &rawPhone,
                                                const std::string &rawEmail) {
  // Cắt khoảng trắng thừa trước khi kiểm tra và lưu
  const std::string username = trimCopy(rawUsername);
  const std::string fullName = trimCopy(rawFullName);
  const std::string phone = trimCopy(rawPhone);
  const std::string email = trimCopy(rawEmail);

  if (username.empty() || password.empty() || fullName.empty() ||
      phone.empty()) {
    return OperationResult::Fail("Vui lòng điền đầy đủ họ tên, số điện thoại, "
                                 "tên đăng nhập và mật khẩu!");
  }
  if (username.find_first_of(" \t") != std::string::npos) {
    return OperationResult::Fail("Tên đăng nhập không được chứa khoảng trắng!");
  }
  if (!isValidPhone(phone)) {
    return OperationResult::Fail(
        "Số điện thoại không hợp lệ! Phải gồm đúng 10 chữ số và bắt đầu bằng 0 "
        "(ví dụ 0912345678).");
  }
  if (!email.empty() && !isValidEmail(email)) {
    return OperationResult::Fail(
        "Email không hợp lệ! Ví dụ đúng: an.nguyen@example.com");
  }
  std::string passErr;
  if (!validatePassword(password, passErr)) {
    return OperationResult::Fail(passErr);
  }

  // Kiểm tra tên đăng nhập đã tồn tại trong toàn hệ thống (cả nhân viên lẫn
  // khách hàng)
  if ((employeeService != nullptr &&
       employeeService->getEmployeeByUsername(username) != nullptr) ||
      (customerService != nullptr &&
       customerService->getCustomerByUsername(username) != nullptr)) {
    return OperationResult::Fail("Tên đăng nhập '" + username +
                                 "' đã được sử dụng! Vui lòng chọn tên khác.");
  }

  // RÀNG BUỘC TOÀN HỆ THỐNG: Mỗi tài khoản lấy số điện thoại làm khóa, KHÔNG có 2 tài khoản cho 1 số điện thoại
  if ((employeeService != nullptr &&
       employeeService->getEmployeeByPhone(phone) != nullptr) ||
      (customerService != nullptr &&
       customerService->getCustomerByPhone(phone) != nullptr)) {
    return OperationResult::Fail("Số điện thoại '" + phone +
                                 "' đã được đăng ký cho một tài khoản khác trong hệ thống!");
  }

  if (customerService == nullptr) {
    return OperationResult::Fail("Dịch vụ khách hàng chưa sẵn sàng!");
  }

  // Lưu xuống file qua CustomerService (Single Source of Truth)
  Vector<std::string> nameParts = StringHelper::split(fullName, ' ');
  std::string first = "", mid = "", last = "";
  if (nameParts.getSize() == 1) {
    first = nameParts[0];
  } else if (nameParts.getSize() == 2) {
    first = nameParts[0];
    last = nameParts[1];
  } else if (nameParts.getSize() >= 3) {
    first = nameParts[0];
    last = nameParts[nameParts.getSize() - 1];
    for (int i = 1; i < nameParts.getSize() - 1; ++i) {
      if (!mid.empty())
        mid += " ";
      mid += nameParts[i];
    }
  }

  Vector<std::string> existingCustIds =
      collectModelIds(customerService->getAllCustomers());
  Vector<std::string> existingAccIds =
      collectAllAccountIds(employeeService, customerService);

  std::string customerId;
  std::string accountId;
  std::string idErr;
  if (!IdGenerator::nextId("CUS", "", existingCustIds, customerId, idErr)) {
    return OperationResult::Fail(idErr);
  }
  if (!IdGenerator::nextId("ACC", "", existingAccIds, accountId, idErr)) {
    return OperationResult::Fail(idErr);
  }

  Name name(first, mid, last);
  Customer cust(customerId, name, phone, email, "", username, password, 0);
  cust.getAccount().setID(accountId);
  std::string serviceErr;
  if (!customerService->registerCustomer(cust, serviceErr)) {
    return OperationResult::Fail(
        !serviceErr.empty() ? serviceErr : "Đăng ký tài khoản thất bại!");
  }

  return OperationResult::Ok("Đăng ký tài khoản thành công! Bạn có thể sử dụng "
                             "tài khoản vừa tạo để đăng nhập.");
}

// Mô phỏng khôi phục mật khẩu cho khách hàng (công khai):
// - Xác minh danh tính qua SĐT hoặc Email đã đăng ký, sau đó băm PBKDF2 và lưu qua CustomerService.
// - Cấm tự đặt lại mật khẩu đối với tài khoản nội bộ (Quản trị viên / Nhân viên) để tránh chiếm quyền.
OperationResult
AppController::resetPasswordSimulation(const std::string &rawUsername,
                                       const std::string &newPassword,
                                       const std::string &rawVerifyContact) {
  const std::string username = trimCopy(rawUsername);
  const std::string contact = trimCopy(rawVerifyContact);
  if (username.empty() || newPassword.empty()) {
    return OperationResult::Fail(
        "Tên đăng nhập và mật khẩu mới không được để trống!");
  }
  if (contact.empty()) {
    return OperationResult::Fail("Vui lòng nhập Số điện thoại hoặc Email đã "
                                 "đăng ký để xác minh danh tính!");
  }
  std::string passErr;
  if (!validatePassword(newPassword, passErr)) {
    return OperationResult::Fail(passErr);
  }

  auto sameText = [](const std::string &a, const std::string &b) {
    if (a.size() != b.size())
      return false;
    for (size_t i = 0; i < a.size(); ++i) {
      if (std::tolower(static_cast<unsigned char>(a[i])) !=
          std::tolower(static_cast<unsigned char>(b[i])))
        return false;
    }
    return true;
  };

  std::string newHashed = PasswordHasher::hash(newPassword);
  if (newHashed.empty()) {
    return OperationResult::Fail("Lỗi khi mã hóa mật khẩu mới!");
  }

  std::string err;

  // 1. Kiểm tra trong CustomerService trước
  if (customerService != nullptr) {
    Customer *cust = customerService->getCustomerByUsername(username);
    if (cust == nullptr) {
      cust = customerService->getCustomerByPhone(username);
    }
    if (cust != nullptr) {
      if (!cust->getAccount().isActive()) {
        return OperationResult::Fail(
            "Tài khoản đã bị vô hiệu hóa, không thể đặt lại mật khẩu!");
      }
      const bool verified =
          (!cust->getPhoneNumber().empty() &&
           cust->getPhoneNumber() == contact) ||
          (!cust->getEmail().empty() && sameText(cust->getEmail(), contact));
      if (!verified) {
        return OperationResult::Fail(
            "Thông tin xác minh (SĐT hoặc Email) không khớp với tài khoản '" +
            username + "'!");
      }
      if (!customerService->setPasswordCredential(cust->getID(), newHashed,
                                                  err)) {
        return OperationResult::Fail(
            !err.empty() ? err : "Lỗi khi lưu mật khẩu mới vào cơ sở dữ liệu!");
      }
      return OperationResult::Ok("Mô phỏng khôi phục mật khẩu thành công! Mật "
                                 "khẩu mới cho tài khoản '" +
                                 username + "' đã có hiệu lực.");
    }
  }

  // 2. Tài khoản nội bộ (Quản trị viên / Nhân viên) bị cấm tự reset để tránh chiếm quyền
  if (employeeService != nullptr) {
    Employee *emp = employeeService->getEmployeeByUsername(username);
    if (emp == nullptr) {
      emp = employeeService->getEmployeeByPhone(username);
    }
    if (emp != nullptr) {
      return OperationResult::Fail(
          "Tài khoản nội bộ (Quản trị viên / Nhân viên) không được phép tự đặt lại mật khẩu. "
          "Vui lòng liên hệ Quản trị viên!");
    }
  }

  return OperationResult::Fail(
      "Không tìm thấy tài khoản với tên đăng nhập: " + username);
}

// Đổi mật khẩu tài khoản đang đăng nhập (yêu cầu đã xác thực):
// - Xác thực lại mật khẩu hiện tại qua luồng login rồi khôi phục phiên.
// - Băm PBKDF2 mật khẩu mới và lưu xuống CustomerService hoặc EmployeeService tương ứng.
OperationResult AppController::changePassword(const std::string &oldPassword,
                                              const std::string &newPassword) {
  if (!currentSession.isAuthenticated) {
    return OperationResult::Fail("Bạn chưa đăng nhập!");
  }
  if (oldPassword.empty() || newPassword.empty()) {
    return OperationResult::Fail(
        "Vui lòng nhập đầy đủ mật khẩu hiện tại và mật khẩu mới!");
  }
  std::string passErr;
  if (!validatePassword(newPassword, passErr)) {
    return OperationResult::Fail(passErr);
  }
  if (newPassword == oldPassword) {
    return OperationResult::Fail("Mật khẩu mới phải khác mật khẩu hiện tại!");
  }

  // Xác thực lại mật khẩu cũ bằng đúng luồng đăng nhập, rồi khôi phục phiên
  // hiện tại
  const UserSessionViewModel savedSession = currentSession;
  LoginRequest verifyReq;
  verifyReq.username = savedSession.username;
  verifyReq.password = oldPassword;
  LoginResponse verifyResp = login(verifyReq);
  currentSession = savedSession;
  if (!verifyResp.result.success) {
    const std::string &errMsg = verifyResp.result.message;
    if (errMsg.find("tạm thời bị khóa") != std::string::npos ||
        errMsg.find("tạm khóa") != std::string::npos) {
      return OperationResult::Fail(errMsg);
    }
    const std::string wrongPrefix = "Mật khẩu không chính xác!";
    if (errMsg.compare(0, wrongPrefix.size(), wrongPrefix) == 0) {
      return OperationResult::Fail("Mật khẩu hiện tại không chính xác!" +
                                   errMsg.substr(wrongPrefix.size()));
    }
    return OperationResult::Fail("Mật khẩu hiện tại không chính xác!");
  }

  std::string newHashed = PasswordHasher::hash(newPassword);
  if (newHashed.empty()) {
    return OperationResult::Fail("Lỗi khi mã hóa mật khẩu mới!");
  }

  std::string err;
  if (savedSession.role == RoleType::CUSTOMER) {
    Customer *cust = customerService
                         ? customerService->getCustomerById(savedSession.userId)
                         : nullptr;
    if (!cust && customerService) {
      cust = customerService->getCustomerByUsername(savedSession.username);
    }
    if (cust && customerService) {
      if (!customerService->setPasswordCredential(cust->getID(), newHashed,
                                                  err)) {
        return OperationResult::Fail(
            !err.empty() ? err : "Lỗi khi lưu mật khẩu mới vào cơ sở dữ liệu!");
      }
    }
  } else {
    Employee *emp = employeeService
                        ? employeeService->getEmployeeById(savedSession.userId)
                        : nullptr;
    if (!emp && employeeService) {
      emp = employeeService->getEmployeeByUsername(savedSession.username);
    }
    if (emp && employeeService) {
      if (!employeeService->setPasswordCredential(emp->getID(), newHashed,
                                                  err)) {
        return OperationResult::Fail(
            !err.empty() ? err : "Lỗi khi lưu mật khẩu mới vào cơ sở dữ liệu!");
      }
    }
  }

  return OperationResult::Ok(
      "Đổi mật khẩu thành công! Hãy dùng mật khẩu mới ở lần đăng nhập sau.");
}

// Đăng xuất: đặt lại phiên làm việc về mặc định và xóa giỏ hàng tạm của khách vãng lai
void AppController::logout() {
  currentSession = UserSessionViewModel();
  userCarts.remove("GUEST");
}

// Lấy thông tin phiên làm việc hiện tại
const UserSessionViewModel &AppController::getCurrentUser() const {
  return currentSession;
}

// === HỆ THỐNG KIỂM SOÁT THỜI GIAN THỰC (REAL-TIME SIMULATION) ===

// Lấy chuỗi ngày giờ mô phỏng hiện tại từ RealTimeManager
std::string AppController::getSimulatedTime() {
  return RealTimeManager::getInstance().getCurrentDateTime();
}

// Lấy chuỗi ngày mô phỏng hiện tại (DD/MM/YYYY)
std::string AppController::getSimulatedDate() {
  return RealTimeManager::getInstance().getCurrentDate();
}

// Đặt mốc thời gian mô phỏng mới (RBAC: chỉ Quản trị viên)
OperationResult AppController::setSimulatedTime(const std::string &newTimeStr) {
  REQUIRE_ADMIN_ROLE();
  if (!RealTimeManager::getInstance().setDateTime(newTimeStr)) {
    return OperationResult::Fail(
        "Định dạng ngày giờ không hợp lệ hoặc không thể lưu file thời gian "
        "(hỗ trợ DD/MM/YYYY HH:MM:SS hoặc YYYY-MM-DD HH:MM:SS)!");
  }
  return OperationResult::Ok(
      "Đã cập nhật mốc thời gian thực của hệ thống thành công!");
}

// Tua tiến hoặc lùi thời gian mô phỏng theo số ngày (RBAC: chỉ Quản trị viên)
OperationResult AppController::advanceSimulatedDays(int days) {
  REQUIRE_ADMIN_ROLE();
  if (!RealTimeManager::getInstance().advanceDays(days)) {
    return OperationResult::Fail(
        "Không thể điều chỉnh hoặc lưu bước nhảy thời gian mô phỏng!");
  }
  return OperationResult::Ok(
      "Đã điều chỉnh bước nhảy thời gian mô phỏng thành công!");
}

// Tăng thời gian mô phỏng theo nhịp giây (yêu cầu đã đăng nhập; vai trò không phải Admin chỉ được tăng 1..60 giây/lần)
void AppController::advanceSimulatedSeconds(int seconds) {
  if (!currentSession.isAuthenticated) {
    return;
  }
  if (!currentSession.isAdmin() && (seconds <= 0 || seconds > 60)) {
    return;
  }
  RealTimeManager::getInstance().advanceSeconds(seconds);
}

// Đồng bộ lại thời gian mô phỏng về đồng hồ thực của hệ thống (RBAC: chỉ Quản trị viên)
OperationResult AppController::resetSimulatedTimeToNow() {
  REQUIRE_ADMIN_ROLE();
  if (!RealTimeManager::getInstance().resetToSystemNow()) {
    return OperationResult::Fail(
        "Không thể đồng bộ hoặc lưu lại thời gian theo đồng hồ thực của máy tính!");
  }
  return OperationResult::Ok(
      "Đã đồng bộ lại thời gian theo đồng hồ thực của máy tính!");
}

// Cập nhật hồ sơ cá nhân của người dùng đang đăng nhập (yêu cầu đã xác thực):
// - Kiểm tra định dạng SĐT, Email và cập nhật trên bản sao xuống CustomerService/EmployeeService.
// - Chỉ cập nhật phiên RAM sau khi ghi tệp thành công để tránh sai lệch trạng thái khi lỗi I/O.
OperationResult AppController::updateProfile(const std::string &fullName,
                                             const std::string &phone,
                                             const std::string &email,
                                             const std::string &address) {
  if (!currentSession.isAuthenticated) {
    return OperationResult::Fail("Bạn chưa đăng nhập!");
  }
  if (fullName.empty() || phone.empty()) {
    return OperationResult::Fail(
        "Họ tên và số điện thoại không được để trống!");
  }
  if (!isValidPhone(trimCopy(phone))) {
    return OperationResult::Fail("Số điện thoại không hợp lệ! Phải gồm đúng 10 "
                                 "chữ số và bắt đầu bằng 0.");
  }
  if (!trimCopy(email).empty() && !isValidEmail(trimCopy(email))) {
    return OperationResult::Fail("Email không hợp lệ!");
  }

  // Cập nhật xuống file qua Service trước (dùng bản sao để tránh UAF/Double-Free và bảo toàn RAM khi ghi lỗi)
  if (currentSession.isCustomer() && customerService != nullptr) {
    Customer *cust = customerService->getCustomerById(currentSession.userId);
    if (cust != nullptr) {
      Vector<std::string> parts = StringHelper::split(fullName, ' ');
      std::string first = parts.getSize() > 0 ? parts[0] : "";
      std::string last = parts.getSize() > 1 ? parts[parts.getSize() - 1] : "";
      std::string mid = "";
      for (int i = 1; i < parts.getSize() - 1; ++i) {
        if (!mid.empty())
          mid += " ";
        mid += parts[i];
      }
      Customer updatedCust = *cust;
      updatedCust.setName(Name(first, mid, last));
      updatedCust.setPhoneNumber(phone);
      updatedCust.setEmail(email);
      updatedCust.setAddress(address);
      std::string serviceErr;
      if (!customerService->updateCustomer(updatedCust, serviceErr)) {
        return OperationResult::Fail(
            !serviceErr.empty() ? serviceErr
                                : "Lỗi khi lưu thông tin hồ sơ vào file!");
      }
    }
  } else if (!currentSession.isCustomer() && employeeService != nullptr) {
    Employee *emp = employeeService->getEmployeeById(currentSession.userId);
    if (emp != nullptr) {
      Vector<std::string> parts = StringHelper::split(fullName, ' ');
      std::string first = parts.getSize() > 0 ? parts[0] : "";
      std::string last = parts.getSize() > 1 ? parts[parts.getSize() - 1] : "";
      std::string mid = "";
      for (int i = 1; i < parts.getSize() - 1; ++i) {
        if (!mid.empty())
          mid += " ";
        mid += parts[i];
      }
      Employee *updatedEmp = emp->clone();
      updatedEmp->setName(Name(first, mid, last));
      updatedEmp->setPhoneNumber(phone);
      updatedEmp->setEmail(email);
      updatedEmp->setAddress(address);
      std::string serviceErr;
      if (!employeeService->updateEmployee(updatedEmp, serviceErr)) {
        delete updatedEmp;
        return OperationResult::Fail(
            !serviceErr.empty() ? serviceErr
                                : "Lỗi khi lưu thông tin hồ sơ vào file!");
      }
    }
  }

  // Cập nhật session RAM sau khi lưu file thành công
  currentSession.fullName = fullName;
  currentSession.phone = phone;
  currentSession.email = email;
  currentSession.address = address;

  return OperationResult::Ok("Cập nhật thông tin hồ sơ thành công!");
}
