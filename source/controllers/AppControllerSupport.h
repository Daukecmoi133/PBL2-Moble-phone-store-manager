/**
 * @file AppControllerSupport.h
 * @brief Tệp hỗ trợ nội bộ dùng chung cho các tệp cài đặt của AppController.
 *
 * Tập trung các hàm tiện ích xác thực dữ liệu đầu vào, xử lý ngày giờ,
 * macro kiểm tra phân quyền theo vai trò (RBAC), hàm thu thập mã định danh
 * và các hàm chuyển đổi giữa đối tượng nghiệp vụ (Model) và ViewModel hiển thị.
 */

#ifndef APP_CONTROLLER_SUPPORT_H
#define APP_CONTROLLER_SUPPORT_H
#include "../../UI/mock/RealTimeManager.h"
#include "../services/AuthService.h"
#include "../services/CustomerService.h"
#include "../services/DiscountService.h"
#include "../services/EmployeeService.h"
#include "../services/InvoiceService.h"
#include "../services/OrderService.h"
#include "../services/PhoneService.h"
#include "../services/ReportService.h"
#include "../services/SupplierService.h"
#include "../services/WarrantyService.h"
#include "../utils/AppClock.h"
#include "../utils/IdGenerator.h"
#include "../utils/PathHelper.h"
#include "../utils/PricingCalculator.h"
#include "../utils/TransactionCoordinator.h"
#include "../core/Algorithms.h"
#include "../core/HashSet.h"
#include "../core/HashTable.h"
#include "../core/Vector.h"
#include "../utils/Utf8Helper.h"
#include "AppController.h"
#include <cctype>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace AppControllerHelpers {
// ---- Tiện ích xác thực dữ liệu đầu vào dùng chung ----

// Tạo bản sao chuỗi đã loại bỏ khoảng trắng ở hai đầu
inline std::string trimCopy(const std::string &s) {
  size_t b = 0, e = s.size();
  while (b < e && std::isspace(static_cast<unsigned char>(s[b])))
    ++b;
  while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1])))
    --e;
  return s.substr(b, e - b);
}

// SĐT Việt Nam: đúng 10 chữ số, bắt đầu bằng 0
inline bool isValidPhone(const std::string &phone) {
  if (phone.size() != 10 || phone[0] != '0')
    return false;
  for (char c : phone) {
    if (!std::isdigit(static_cast<unsigned char>(c)))
      return false;
  }
  return true;
}

// Email cơ bản: có đúng 1 '@', phần tên khác rỗng, miền có dấu '.' không ở
// đầu/cuối, không có khoảng trắng
inline bool isValidEmail(const std::string &email) {
  size_t at = email.find('@');
  if (at == std::string::npos || at == 0 ||
      email.find('@', at + 1) != std::string::npos)
    return false;
  for (char c : email) {
    if (std::isspace(static_cast<unsigned char>(c)))
      return false;
  }
  std::string domain = email.substr(at + 1);
  size_t dot = domain.find('.');
  return dot != std::string::npos && dot > 0 && domain.back() != '.';
}

// Phân tích ngày DD/MM/YYYY nghiêm ngặt (kiểm tra tháng, số ngày trong tháng,
// năm nhuận)
inline bool parseDateDMY(const std::string &s, int &d, int &m, int &y) {
  int consumed = 0;
  if (std::sscanf(s.c_str(), "%d/%d/%d%n", &d, &m, &y, &consumed) != 3)
    return false;
  if (static_cast<size_t>(consumed) != s.size())
    return false;
  if (y < 1900 || y > 9999 || m < 1 || m > 12 || d < 1)
    return false;
  static const int daysInMonth[] = {31, 28, 31, 30, 31, 30,
                                    31, 31, 30, 31, 30, 31};
  int maxDay = daysInMonth[m - 1];
  bool leap = (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
  if (m == 2 && leap)
    maxDay = 29;
  return d <= maxDay;
}

// Định dạng ngày giờ theo mẫu DD/MM/YYYY HH:MM để hiển thị rút gọn
inline std::string formatDateTimeMinute(const DateTime &dt) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%02d/%02d/%04d %02d:%02d", dt.day, dt.month,
                dt.year, dt.hour, dt.minute);
  return std::string(buf);
}

// Tính số ngày lịch chênh lệch (toDate - fromDate) bằng công thức ngày dân dụng
inline int calculateCivilDayDiff(const DateTime &fromDate,
                                 const DateTime &toDate) {
  auto daysFromCivil = [](int y, int m, int d) -> int {
    y -= m <= 2;
    const int era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(y - era * 400);
    const unsigned doy = (153 * (m > 2 ? m - 3 : m + 9) + 2) / 5 + d - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + static_cast<int>(doe) - 719468;
  };
  return daysFromCivil(toDate.year, toDate.month, toDate.day) -
         daysFromCivil(fromDate.year, fromDate.month, fromDate.day);
}

// Macro kiểm tra phân quyền ở tầng nghiệp vụ (RBAC):
// chặn thao tác nhạy cảm dù hàm controller bị gọi trực tiếp mà bỏ qua giao diện.
// - REQUIRE_ADMIN_ROLE: chỉ cho phép Quản trị viên (ADMIN).
// - REQUIRE_ADMIN_OR_WAREHOUSE_ROLE: cho phép Quản trị viên hoặc Thủ kho.
// - REQUIRE_ADMIN_OR_SALES_ROLE: cho phép Quản trị viên hoặc Nhân viên bán hàng.
#define REQUIRE_ADMIN_ROLE()                                                   \
  do {                                                                         \
    if (!currentSession.isAuthenticated || !currentSession.isAdmin()) {        \
      return OperationResult::Fail(                                            \
          "Từ chối truy cập: Thao tác này chỉ dành cho Quản trị viên!");       \
    }                                                                          \
  } while (0)

#define REQUIRE_ADMIN_OR_WAREHOUSE_ROLE()                                      \
  do {                                                                         \
    if (!currentSession.isAuthenticated ||                                     \
        !(currentSession.isAdmin() || currentSession.isWarehouse())) {         \
      return OperationResult::Fail("Từ chối truy cập: Thao tác này chỉ dành "  \
                                   "cho Quản trị viên hoặc Thủ kho!");         \
    }                                                                          \
  } while (0)

#define REQUIRE_ADMIN_OR_SALES_ROLE()                                          \
  do {                                                                         \
    if (!currentSession.isAuthenticated ||                                     \
        !(currentSession.isAdmin() || currentSession.isSales())) {             \
      return OperationResult::Fail(                                            \
          "Từ chối truy cập: Thao tác này chỉ dành cho Nhân viên Bán hàng "    \
          "hoặc Quản trị viên!");                                              \
    }                                                                          \
  } while (0)

// Thu thập danh sách mã định danh từ tập bản ghi có trường thành viên .id
template <typename Records>
inline Vector<std::string> collectIds(const Records &records) {
  Vector<std::string> ids;
  ids.reserve(records.size());
  for (const auto &record : records)
    ids.push_back(record.id);
  return ids;
}

// Thu thập danh sách mã định danh từ Vector đối tượng Model (gọi getID())
template <typename Vec>
inline Vector<std::string> collectModelIds(const Vec &records) {
  Vector<std::string> ids;
  ids.reserve(static_cast<size_t>(records.getSize()));
  for (int i = 0; i < records.getSize(); ++i) {
    ids.push_back(records[i].getID());
  }
  return ids;
}

// Thu thập danh sách mã định danh từ Vector con trỏ đối tượng Model đa hình
template <typename PtrVec>
inline Vector<std::string> collectPtrIds(const PtrVec &records) {
  Vector<std::string> ids;
  ids.reserve(static_cast<size_t>(records.getSize()));
  for (int i = 0; i < records.getSize(); ++i) {
    if (records[i] != nullptr) {
      ids.push_back(records[i]->getID());
    }
  }
  return ids;
}

// Gom toàn bộ mã tài khoản (ACC-...) hiện có của cả nhân viên lẫn khách hàng để sinh mã mới không trùng
inline Vector<std::string>
collectAllAccountIds(const EmployeeService *empService,
                     const CustomerService *custService) {
  Vector<std::string> ids;
  if (empService != nullptr) {
    const Vector<Employee *> &emps = empService->getAllEmployees();
    for (int i = 0; i < emps.getSize(); ++i) {
      if (emps[i] != nullptr && !emps[i]->getAccount().getID().empty()) {
        ids.push_back(emps[i]->getAccount().getID());
      }
    }
  }
  if (custService != nullptr) {
    const Vector<Customer> &custs = custService->getAllCustomers();
    for (int i = 0; i < custs.getSize(); ++i) {
      if (!custs[i].getAccount().getID().empty()) {
        ids.push_back(custs[i].getAccount().getID());
      }
    }
  }
  return ids;
}

// ==== Các hàm chuyển đổi Model <-> ViewModel ====

// Phân tách chuỗi thông số kỹ thuật chi tiết dạng "Nhãn: Giá trị" theo từng dòng
inline Vector<std::pair<std::string, std::string>>
parseDetailedSpecs(const std::string &raw) {
  Vector<std::pair<std::string, std::string>> result;
  std::istringstream stream(raw);
  std::string line;
  while (std::getline(stream, line)) {
    if (!line.empty() && line.back() == '\r')
      line.pop_back();
    std::string trimmed = StringHelper::trim(line);
    if (trimmed.empty())
      continue;
    size_t col = trimmed.find(':');
    if (col != std::string::npos) {
      std::string label = StringHelper::trim(trimmed.substr(0, col));
      std::string val = StringHelper::trim(trimmed.substr(col + 1));
      while (!label.empty() &&
             (label[0] == '-' || label[0] == '+' || label[0] == ' ')) {
        label = StringHelper::trim(label.substr(1));
      }
      if (!label.empty() && !val.empty()) {
        result.push_back({label, val});
      }
    }
  }
  return result;
}

// Chuyển danh sách cặp thông số kỹ thuật về chuỗi nhiều dòng để lưu vào Thongsokythuat.txt
inline std::string serializeDetailedSpecs(
    const Vector<std::pair<std::string, std::string>> &specs) {
  std::ostringstream ss;
  for (const auto &kv : specs) {
    ss << kv.first << ":" << kv.second << "\n";
  }
  return ss.str();
}

// Chuyển đổi Model Phone kết hợp ảnh, dữ liệu marketing, mô tả và tồn kho giữ chỗ sang ProductItemViewModel
inline ProductItemViewModel
phoneToViewModel(const Phone &p, PhoneService *ps = nullptr,
                 ProductMarketingRepository *mktRepo = nullptr,
                 ProductDescriptionRepository *descRepo = nullptr,
                 int reservedStock = 0) {
  ProductItemViewModel vm;
  vm.id = p.getID();
  vm.name = p.getName();
  vm.brand = p.getBrand();
  vm.os = p.getOperatingSystem();
  vm.importPrice = p.getImportPrice();
  vm.sellingPrice = p.getSellingPrice();
  vm.actualStock = p.getQuantity();
  vm.reservedStock = (reservedStock > 0) ? reservedStock : 0;
  vm.manufacturer = p.getManufacturer();
  vm.specs = p.getSpecifications();

  // Thông số chi tiết từ Thongsokythuat.txt
  std::string rawSpecs = p.getDetailedSpecifications();
  if (!rawSpecs.empty()) {
    vm.detailedSpecs = parseDetailedSpecs(rawSpecs);
  }
  if (vm.detailedSpecs.empty() && !vm.specs.empty()) {
    auto parts = StringHelper::split(vm.specs, ',');
    auto isCpuLower = [](const std::string &lowerToken) {
      return lowerToken.find("snapdragon") != std::string::npos ||
             lowerToken.find("apple a") != std::string::npos ||
             lowerToken.find("apple m") != std::string::npos ||
             lowerToken.find("bionic") != std::string::npos ||
             lowerToken.find("dimensity") != std::string::npos ||
             lowerToken.find("exynos") != std::string::npos ||
             lowerToken.find("helio") != std::string::npos ||
             lowerToken.find("tensor") != std::string::npos ||
             lowerToken.find("kirin") != std::string::npos ||
             lowerToken.find("chip") != std::string::npos ||
             lowerToken.find("cpu") != std::string::npos;
    };
    for (int i = 0; i < parts.getSize(); ++i) {
      std::string t = StringHelper::trim(parts[i]);
      if (t.empty()) {
        continue;
      }
      std::string tLower = t;
      for (char &ch : tLower) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
      }
      if (tLower.find("inch") != std::string::npos ||
          tLower.find("amoled") != std::string::npos ||
          tLower.find("oled") != std::string::npos) {
        vm.detailedSpecs.push_back({"Màn hình", t});
      } else if (tLower.find("ram") != std::string::npos) {
        vm.detailedSpecs.push_back({"Bộ nhớ RAM", t});
      } else if (t.find("GB") != std::string::npos ||
                 t.find("TB") != std::string::npos) {
        vm.detailedSpecs.push_back({"Bộ nhớ trong (ROM)", t});
      } else if (tLower.find("mah") != std::string::npos) {
        vm.detailedSpecs.push_back({"Dung lượng pin", t});
      } else if (isCpuLower(tLower)) {
        vm.detailedSpecs.push_back({"Vi xử lý (CPU)", t});
      } else {
        vm.detailedSpecs.push_back({"Thông số khác", t});
      }
    }
  }

  // Ảnh sản phẩm
  if (ps != nullptr && ps->getProductImageRepository() != nullptr) {
    auto imgRecs = ps->getProductImageRepository()->getImagesForProduct(vm.id);
    if (!imgRecs.empty()) {
      vm.images.reserve(imgRecs.size());
      for (const auto &r : imgRecs) {
        vm.images.push_back(
            ProductImageItem(r.imagePath, r.isPrimary == 1, r.displayOrder));
      }
      vm.imageUrl = imgRecs[0].imagePath;
    } else {
      std::string primaryImg = ps->getProductImagePath(vm.id);
      if (!primaryImg.empty()) {
        vm.imageUrl = primaryImg;
      }
    }
  }
  if (vm.imageUrl.empty() && !vm.images.empty()) {
    vm.imageUrl = vm.images[0].path;
  }
  if (vm.imageUrl.empty() && vm.id == "PHN-000101") {
    vm.imageUrl = "Device/productImages/oppo_reno_16_f_5g_bac.png";
  }

  // Dữ liệu Marketing & Khuyến mãi
  if (mktRepo != nullptr) {
    const ProductMarketingRecord *mkt = mktRepo->findByProductId(vm.id);
    if (mkt != nullptr) {
      vm.listPrice = mkt->listPrice;
      vm.saleStart = mkt->saleStart;
      vm.saleEnd = mkt->saleEnd;
      vm.installmentEnabled = mkt->installmentEnabled;
      vm.installmentNote = mkt->installmentNote;
      vm.colors = mkt->colors;
      vm.warrantyMonths = mkt->warrantyMonths;
      vm.returnDays = mkt->returnDays;
    }
  }

  // Dữ liệu mô tả sản phẩm
  if (descRepo != nullptr) {
    const ProductDescriptionRecord *desc = descRepo->findByProductId(vm.id);
    if (desc != nullptr) {
      vm.shortHighlights = desc->shortHighlights;
      vm.description = desc->description;
    }
  }

  // Tách dòng máy (baseModel), màu sắc (color) và dung lượng (capacity) từ tên sản phẩm
  std::string rawName = vm.name;
  size_t dashPos = rawName.find(" - ");
  std::string modelPart =
      (dashPos != std::string::npos) ? rawName.substr(0, dashPos) : rawName;
  if (dashPos != std::string::npos) {
    vm.color = StringHelper::trim(rawName.substr(dashPos + 3));
  } else if (!vm.colors.empty()) {
    vm.color = vm.colors[0];
  } else {
    vm.color = "Mặc định";
  }

  static const char *const knownCaps[] = {"2TB",  "1TB",  "512GB", "256GB",
                                          "128GB", "64GB", "32GB"};
  for (const char *cap : knownCaps) {
    if (modelPart.find(cap) != std::string::npos ||
        vm.specs.find(cap) != std::string::npos) {
      vm.capacity = cap;
      break;
    }
  }

  std::string base = modelPart;
  if (!vm.capacity.empty()) {
    size_t capPos = base.find(vm.capacity);
    if (capPos != std::string::npos) {
      base.erase(capPos, vm.capacity.size());
    }
  }
  vm.baseModel = StringHelper::trim(base);
  if (vm.baseModel.empty())
    vm.baseModel = modelPart;

  if (vm.imageUrl.empty()) {
    if (vm.baseModel.find("iPhone 15") != std::string::npos) {
      vm.imageUrl = "Device/productImages/iphone_15_pro_max_256gb.png";
    } else if (vm.baseModel.find("Oppo Reno") != std::string::npos) {
      vm.imageUrl = "Device/productImages/oppo_reno_16_f_5g_bac.png";
    }
  }

  vm.calculateStockStatus();
  return vm;
}

// Chuyển đổi Model Customer sang CustomerItemViewModel (kèm phân hạng theo điểm tích lũy)
inline CustomerItemViewModel customerToViewModel(const Customer &c) {
  CustomerItemViewModel vm;
  vm.id = c.getID();
  vm.username = c.getAccount().getUsername();
  vm.firstName = c.getName().firstName;
  vm.middleName = c.getName().middleName;
  vm.lastName = c.getName().lastName;
  vm.fullName = c.getName().getFullName();
  vm.phone = c.getPhoneNumber();
  vm.email = c.getEmail();
  vm.address = c.getAddress();
  vm.points = c.getPoints();
  vm.updateTier();
  return vm;
}

// Chuyển đổi Model Employee đa hình sang EmployeeItemViewModel
inline EmployeeItemViewModel employeeToViewModel(const Employee *e) {
  EmployeeItemViewModel vm;
  if (!e)
    return vm;
  vm.id = e->getID();
  vm.firstName = e->getName().firstName;
  vm.middleName = e->getName().middleName;
  vm.lastName = e->getName().lastName;
  vm.fullName = e->getName().getFullName();
  vm.phone = e->getPhoneNumber();
  vm.email = e->getEmail();
  vm.address = e->getAddress();
  vm.username = e->getAccount().getUsername();
  vm.role = e->getRoleType();
  vm.roleName = roleTypeToString(vm.role);
  vm.salary = e->getSalary();
  vm.isActive = e->getAccount().isActive();
  return vm;
}

// Chuyển thông tin tài khoản của Khách hàng sang AccountItemViewModel
inline AccountItemViewModel customerToAccountViewModel(const Customer &c) {
  AccountItemViewModel vm;
  vm.id = c.getAccount().getID().empty() ? ("ACC-" + c.getID())
                                         : c.getAccount().getID();
  vm.username = c.getAccount().getUsername();
  vm.phone = c.getPhoneNumber();
  vm.role = RoleType::CUSTOMER;
  vm.roleName = "Khách hàng";
  vm.isActive = c.getAccount().isActive();
  vm.linkedEntityId = c.getID();
  vm.linkedFullName = c.getName().getFullName();
  return vm;
}

// Chuyển thông tin tài khoản của Nhân viên sang AccountItemViewModel
inline AccountItemViewModel employeeToAccountViewModel(const Employee *e) {
  AccountItemViewModel vm;
  if (!e)
    return vm;
  vm.id = e->getAccount().getID().empty() ? ("ACC-" + e->getID())
                                          : e->getAccount().getID();
  vm.username = e->getAccount().getUsername();
  vm.phone = e->getPhoneNumber();
  vm.role = e->getRoleType();
  vm.roleName = roleTypeToString(vm.role);
  vm.isActive = e->getAccount().isActive();
  vm.linkedEntityId = e->getID();
  vm.linkedFullName = e->getName().getFullName();
  return vm;
}

// Chuyển đổi Model Supplier sang SupplierItemViewModel
inline SupplierItemViewModel supplierToViewModel(const Supplier &s) {
  SupplierItemViewModel vm;
  vm.id = s.getID();
  vm.companyName = s.getCompanyName();
  vm.taxCode = s.getTaxCode();
  vm.contactPerson = s.getFullName();
  vm.phone = s.getPhoneNumber();
  vm.email = s.getEmail();
  vm.address = s.getAddress();
  return vm;
}

// Chuyển đổi Model DiscountCode sang DiscountItemViewModel (kiểm tra hiệu lực theo AppClock)
inline DiscountItemViewModel discountToViewModel(const DiscountCode &d) {
  DiscountItemViewModel vm;
  vm.id = d.getCode();
  vm.code = d.getCode();
  vm.typeName = (d.getType() == DiscountType::PERCENTAGE) ? "Giảm phần trăm (%)"
                                                          : "Số tiền cố định";
  vm.value = d.getValue();
  if (d.getType() == DiscountType::PERCENTAGE) {
    vm.formattedValue = std::to_string(static_cast<int>(d.getValue())) + "%";
  } else {
    vm.formattedValue = StringHelper::formatCurrency(d.getValue()) + " đ";
  }
  vm.minOrderValue = d.getMinOrderValue();
  vm.maxDiscountAmount = d.getMaxDiscountValue();
  vm.expiryDate = d.getEndDate().toDateString();
  vm.usedCount = d.getUsedCount();
  vm.maxUsage = d.getMaxUsage();
  vm.isValid = d.isValid(AppClock::now());
  std::string conditionText =
      (d.getMinOrderValue() <= 0)
          ? "Áp dụng cho mọi đơn hàng"
          : ("Đơn từ " + StringHelper::formatCurrency(d.getMinOrderValue()) +
             " đ");
  if (d.getType() == DiscountType::PERCENTAGE) {
    vm.description = "Giảm " + std::to_string(static_cast<int>(d.getValue())) +
                     "% (" + conditionText + ")";
  } else {
    vm.description = "Giảm " + StringHelper::formatCurrency(d.getValue()) +
                     " đ (" + conditionText + ")";
  }
  return vm;
}

// Chuyển đổi Model Order sang OrderItemViewModel (bổ sung tên khách hàng và phân tích giá/VAT)
inline OrderItemViewModel
orderToViewModel(const Order &o, CustomerService *customerService = nullptr) {
  OrderItemViewModel vm;
  vm.id = o.getID();
  vm.customerId = o.getCustomerId();
  vm.customerName = o.getShippingInfo().getReceiverName();
  if (vm.customerName.empty() && customerService != nullptr &&
      !vm.customerId.empty()) {
    Customer *c = customerService->getCustomerById(vm.customerId);
    if (c != nullptr) {
      vm.customerName = c->getName().getFullName();
    }
  }
  vm.orderTime = o.getOrderTime().toString();
  vm.status = o.getStatus();
  vm.statusText = orderStatusToString(o.getStatus());
  vm.deliveryMethod = o.getDeliveryMethod();
  vm.deliveryMethodText = deliveryMethodToString(o.getDeliveryMethod());
  vm.paymentMethod = o.getPaymentMethod();
  vm.paymentMethodText = paymentMethodToString(o.getPaymentMethod());
  vm.paymentStatus = (o.getStatus() == OrderStatus::COMPLETED ||
                      o.getPaymentMethod() == PaymentMethod::BANK_TRANSFER)
                         ? PaymentStatus::PAID
                         : PaymentStatus::UNPAID;
  vm.paymentStatusText = paymentStatusToString(vm.paymentStatus);
  const PricingBreakdown pb = o.getPricingBreakdown();
  vm.subtotal = pb.subtotal;
  vm.discountAmount = pb.discountAmount;
  vm.discountCode = o.getDiscountCode();
  vm.netRevenue = pb.taxableAmount;
  vm.vatRate = pb.vatRate;
  vm.vatAmount = pb.vatAmount;
  vm.isLegacyNoVat = o.isLegacyNoVat();
  vm.total = pb.grandTotal;
  vm.receiverName = o.getShippingInfo().getReceiverName();
  vm.receiverPhone = o.getShippingInfo().getPhoneNumber();
  vm.deliveryAddress = o.getShippingInfo().getAddress();

  const Vector<OrderDetail> &details = o.getDetails();
  for (int i = 0; i < details.getSize(); ++i) {
    OrderDetailItemViewModel dvm;
    dvm.phoneId = details[i].getPhoneId();
    dvm.phoneName = details[i].getPhoneName();
    dvm.quantity = details[i].getQuantity();
    dvm.unitPrice = details[i].getUnitPrice();
    dvm.subtotal = details[i].getSubtotal();
    vm.details.push_back(dvm);
  }
  return vm;
}

// Chuyển đổi Model Invoice sang InvoiceItemViewModel (liên kết tên khách hàng, nhân viên và VAT)
inline InvoiceItemViewModel
invoiceToViewModel(const Invoice &inv,
                   CustomerService *customerService = nullptr,
                   EmployeeService *employeeService = nullptr) {
  InvoiceItemViewModel vm;
  vm.id = inv.getID();
  vm.orderId = inv.getOrderId();
  vm.customerId = inv.getCustomerId();
  if (customerService != nullptr && !vm.customerId.empty()) {
    Customer *c = customerService->getCustomerById(vm.customerId);
    if (c != nullptr) {
      vm.customerName = c->getName().getFullName();
    }
  }
  if (vm.customerName.empty()) {
    vm.customerName = vm.customerId.empty()
                          ? "Khách vãng lai"
                          : ("Khách hàng " + vm.customerId);
  }
  vm.employeeId = inv.getEmployeeId();
  if (employeeService != nullptr && !vm.employeeId.empty()) {
    Employee *e = employeeService->getEmployeeById(vm.employeeId);
    if (e != nullptr) {
      vm.employeeName = e->getName().getFullName();
    }
  }
  if (vm.employeeName.empty())
    vm.employeeName = "Nhân viên " + vm.employeeId;
  vm.paymentMethod = inv.getPaymentMethod();
  vm.paymentMethodText = paymentMethodToString(inv.getPaymentMethod());
  vm.createTime = inv.getCreateTime().toString();
  const PricingBreakdown pb = inv.getPricingBreakdown();
  vm.subtotal = pb.subtotal;
  vm.discountAmount = pb.discountAmount;
  vm.discountCode = inv.getDiscountCode();
  vm.netRevenue = pb.taxableAmount;
  vm.vatRate = pb.vatRate;
  vm.vatAmount = pb.vatAmount;
  vm.isLegacyNoVat = inv.isLegacyNoVat();
  vm.total = pb.grandTotal;

  const Vector<OrderDetail> &details = inv.getDetails();
  for (int i = 0; i < details.getSize(); ++i) {
    OrderDetailItemViewModel dvm;
    dvm.phoneId = details[i].getPhoneId();
    dvm.phoneName = details[i].getPhoneName();
    dvm.quantity = details[i].getQuantity();
    dvm.unitPrice = details[i].getUnitPrice();
    dvm.subtotal = details[i].getSubtotal();
    vm.details.push_back(dvm);
  }
  return vm;
}

// Chuyển đổi Model ImportReceipt sang GoodsReceiptSummaryViewModel (liên kết tên NCC và thủ kho)
inline GoodsReceiptSummaryViewModel
receiptToViewModel(const ImportReceipt &r,
                   SupplierService *supplierService = nullptr,
                   EmployeeService *employeeService = nullptr) {
  GoodsReceiptSummaryViewModel vm;
  vm.id = r.getID();
  vm.supplierId = r.getSupplierId();
  if (supplierService != nullptr && !vm.supplierId.empty()) {
    Supplier *s = supplierService->getSupplierById(vm.supplierId);
    if (s != nullptr) {
      vm.supplierName = s->getCompanyName();
    }
  }
  if (vm.supplierName.empty())
    vm.supplierName = "NCC " + vm.supplierId;
  vm.employeeId = r.getEmployeeId();
  if (employeeService != nullptr && !vm.employeeId.empty()) {
    Employee *e = employeeService->getEmployeeById(vm.employeeId);
    if (e != nullptr) {
      vm.employeeName = e->getName().getFullName();
    }
  }
  if (vm.employeeName.empty())
    vm.employeeName = "Nhân viên kho " + vm.employeeId;
  vm.importTime = r.getImportTime().toString();
  vm.totalAmount = r.calculateTotal();

  const Vector<OrderDetail> &details = r.getDetails();
  for (int i = 0; i < details.getSize(); ++i) {
    GoodsReceiptDetailViewModel dvm;
    dvm.phoneId = details[i].getPhoneId();
    dvm.phoneName = details[i].getPhoneName();
    dvm.quantity = details[i].getQuantity();
    dvm.importPrice = details[i].getUnitPrice();
    dvm.subtotal = details[i].getSubtotal();
    vm.details.push_back(dvm);
  }
  return vm;
}

// Chuyển đổi Model WarrantyRequest sang WarrantyItemViewModel (tính hạn và số ngày bảo hành còn lại)
inline WarrantyItemViewModel
warrantyToViewModel(const WarrantyRequest &req,
                    CustomerService *customerService,
                    WarrantyService *warrantyService, const DateTime &now) {
  WarrantyItemViewModel vm;
  vm.id = req.getId();
  vm.orderId = req.getOrderId();
  vm.phoneId = req.getPhoneId();
  vm.phoneName = req.getPhoneName();
  vm.customerId = req.getCustomerId();

  if (customerService != nullptr && !req.getCustomerId().empty()) {
    Customer *cust = customerService->getCustomerById(req.getCustomerId());
    if (cust != nullptr) {
      vm.customerName = cust->getName().getFullName();
      vm.customerPhone = cust->getPhoneNumber();
    }
  }
  if (vm.customerName.empty()) {
    vm.customerName =
        req.getCustomerId().empty() ? "Khách vãng lai" : req.getCustomerId();
  }

  vm.requestDate = formatDateTimeMinute(req.getCreatedAt());
  vm.status = req.getStatus();
  vm.statusText = warrantyStatusToString(req.getStatus());
  vm.issueDescription = req.getIssueDescription();
  vm.technicianNote = req.getTechnicianNote();
  vm.resolution = req.getResolution();
  vm.createdAt = req.getCreatedAt().toString();
  vm.updatedAt = req.getUpdatedAt().toString();

  if (warrantyService != nullptr) {
    WarrantyService::WarrantyCoverage cov;
    std::string covErr;
    if (warrantyService->getCoverage(req.getOrderId(), req.getPhoneId(), now,
                                     cov, covErr)) {
      vm.invoiceId = cov.invoiceId;
      vm.expireDate = cov.expireDate.toDateString();
      vm.remainingDays = calculateCivilDayDiff(now, cov.expireDate);
      if (vm.phoneName.empty() && !cov.phoneName.empty()) {
        vm.phoneName = cov.phoneName;
      }
    }
  }

  return vm;
}

} // namespace AppControllerHelpers

#endif // APP_CONTROLLER_SUPPORT_H
