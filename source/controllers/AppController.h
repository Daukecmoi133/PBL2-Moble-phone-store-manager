/**
 * @file AppController.h
 * @brief Lớp điều phối trung tâm (Application Facade) của hệ thống quản lý cửa hàng điện thoại.
 *
 * Chịu trách nhiệm kết nối tầng giao diện (UI / ViewModel) với các dịch vụ nghiệp vụ
 * (10 Core Services) và các kho lưu trữ bổ trợ (marketing, mô tả sản phẩm, cấu hình cửa hàng).
 * Đảm nhận kiểm soát phiên làm việc, phân quyền theo vai trò (RBAC), quản lý giỏ hàng,
 * chống dò mật khẩu (brute-force) và điều phối giao dịch đa tệp (FileTransaction).
 */

#ifndef APP_CONTROLLER_H
#define APP_CONTROLLER_H

#include "../../UI/viewmodels/AccountViewModel.h"
#include "../../UI/viewmodels/AuthViewModels.h"
#include "../../UI/viewmodels/CartViewModel.h"
#include "../../UI/viewmodels/CustomerViewModel.h"
#include "../../UI/viewmodels/DiscountViewModel.h"
#include "../../UI/viewmodels/EmployeeViewModel.h"
#include "../../UI/viewmodels/GoodsReceiptViewModel.h"
#include "../../UI/viewmodels/InvoiceViewModel.h"
#include "../../UI/viewmodels/OperationResult.h"
#include "../../UI/viewmodels/OrderViewModel.h"
#include "../../UI/viewmodels/ProductViewModel.h"
#include "../../UI/viewmodels/ReviewViewModel.h"
#include "../../UI/viewmodels/StatisticsViewModel.h"
#include "../../UI/viewmodels/SupplierViewModel.h"
#include "../../UI/viewmodels/WarrantyViewModel.h"
#include "../core/HashTable.h"
#include "../core/Vector.h"
#include "../repositories/ProductDescriptionRepository.h"
#include "../repositories/ProductMarketingRepository.h"
#include "../repositories/StoreSettingsRepository.h"
#include <chrono>
#include <string>


// Khai báo trước các lớp Service cốt lõi
class PhoneService;
class OrderService;
class CustomerService;
class EmployeeService;
class InvoiceService;
class SupplierService;
class DiscountService;
class ReportService;
class AuthService;
class WarrantyService;

class AppController {
private:
  PhoneService *phoneService;
  OrderService *orderService;
  CustomerService *customerService;
  EmployeeService *employeeService;
  InvoiceService *invoiceService;
  SupplierService *supplierService;
  DiscountService *discountService;
  ReportService *reportService;
  AuthService *authService;
  WarrantyService *warrantyService;

  // Trạng thái phiên làm việc hiện tại của người dùng
  UserSessionViewModel currentSession;

  // Các kho dữ liệu bổ trợ (marketing, mô tả chi tiết, cấu hình cửa hàng) và giỏ hàng theo từng tài khoản
  ProductMarketingRepository marketingRepo;
  ProductDescriptionRepository descriptionRepo;
  StoreSettingsRepository storeSettingsRepo;
  HashTable<std::string, CartSummaryViewModel> userCarts;

  // Cơ chế chống dò mật khẩu (brute-force): khóa tạm thời 5 phút sau 5 lần đăng nhập sai liên tiếp
  struct LoginThrottleState {
    int failedCount = 0;
    std::chrono::steady_clock::time_point lockUntil{};
  };
  static constexpr int MAX_LOGIN_ATTEMPTS = 5;
  static constexpr int LOGIN_LOCKOUT_SECONDS = 300;
  HashTable<std::string, LoginThrottleState> loginAttempts;

  // Tính số lượng tồn kho đang bị giữ chỗ bởi các đơn hàng chưa trừ kho thực tế
  HashTable<std::string, int> computeReservedStockMap() const;
  int computeReservedStockForPhone(const std::string &phoneId) const;

public:
  StoreSettingsRepository &getStoreSettings() { return storeSettingsRepo; }
  const StoreSettingsRepository &getStoreSettings() const {
    return storeSettingsRepo;
  }
  ProductMarketingRepository &getMarketingRepo() { return marketingRepo; }
  ProductDescriptionRepository &getDescriptionRepo() { return descriptionRepo; }
  // Khởi tạo AppController với các Service được tiêm từ tầng khởi chạy (Dependency Injection)
  AppController(PhoneService *ps = nullptr, OrderService *os = nullptr,
                CustomerService *cs = nullptr, EmployeeService *es = nullptr,
                InvoiceService *is = nullptr, SupplierService *ss = nullptr,
                DiscountService *ds = nullptr, ReportService *rs = nullptr,
                AuthService *as = nullptr, WarrantyService *ws = nullptr);

  // === QUY TẮC MẬT KHẨU DÙNG CHUNG (ĐĂNG KÝ / ĐỔI MẬT KHẨU / KHÔI PHỤC MẬT KHẨU) ===
  static constexpr size_t MIN_PASSWORD_LENGTH = 8;
  static constexpr size_t MAX_PASSWORD_LENGTH = 20;

  struct PasswordRuleStatus {
    bool lengthValid = false;     // Có số kí tự từ 8 đến 20 kí tự
    bool complexityValid = false; // Tối thiểu 1 kí tự thường, 1 kí tự hoa, 1 kí tự số và 1 kí tự đặc biệt
    bool noSpaceValid = false;    // Không có dấu cách

    bool hasLower = false;
    bool hasUpper = false;
    bool hasDigit = false;
    bool hasSpecial = false;
    bool hasSpace = false;
    size_t charCount = 0;

    bool isAllValid() const {
      return lengthValid && complexityValid && noSpaceValid;
    }
  };

  static PasswordRuleStatus evaluatePasswordRules(const std::string &password);
  static bool validatePassword(const std::string &password,
                               std::string &errorMessage);

  // === XÁC THỰC & PHIÊN LÀM VIỆC ===
  LoginResponse login(const LoginRequest &request);
  OperationResult registerCustomer(const std::string &username,
                                   const std::string &password,
                                   const std::string &fullName,
                                   const std::string &phone,
                                   const std::string &email);
  OperationResult resetPasswordSimulation(const std::string &username,
                                          const std::string &newPassword,
                                          const std::string &verifyContact);
  OperationResult changePassword(const std::string &oldPassword,
                                 const std::string &newPassword);
  void logout();
  const UserSessionViewModel &getCurrentUser() const;
  OperationResult updateProfile(const std::string &fullName,
                                const std::string &phone,
                                const std::string &email,
                                const std::string &address);

  // === HỆ THỐNG KIỂM SOÁT THỜI GIAN THỰC (REAL-TIME SIMULATION) ===
  std::string getSimulatedTime();
  std::string getSimulatedDate();
  OperationResult setSimulatedTime(const std::string &newTimeStr);
  OperationResult advanceSimulatedDays(int days);
  void advanceSimulatedSeconds(int seconds = 1);
  OperationResult resetSimulatedTimeToNow();

  // === SẢN PHẨM ===
  Vector<ProductItemViewModel>
  getProducts(const ProductFilterRequest &filter = ProductFilterRequest());
  ProductItemViewModel getProductById(const std::string &id);
  Vector<ProductItemViewModel> getProductVariants(const std::string &phoneIdOrBaseModel);
  OperationResult addProduct(const ProductItemViewModel &product);
  OperationResult updateProduct(const ProductItemViewModel &product);
  OperationResult deleteProduct(const std::string &id);
  OperationResult updateProductImage(const std::string &productId,
                                     const std::string &imageFilePath);
  Vector<ProductReviewViewModel>
  getProductReviews(const std::string &phoneId);
  bool canCustomerReviewProduct(const std::string &customerId, const std::string &phoneId);
  OperationResult addProductReview(const std::string &phoneId, int ratingStars,
                                   const std::string &comment);

  // === GIỎ HÀNG & CHECKOUT ===
  CartSummaryViewModel getCart(const std::string &customerId);
  OperationResult addToCart(const std::string &customerId,
                            const std::string &phoneId, int quantity = 1);
  OperationResult updateCartQuantity(const std::string &customerId,
                                     const std::string &phoneId,
                                     int newQuantity);
  OperationResult removeFromCart(const std::string &customerId,
                                 const std::string &phoneId);
  OperationResult applyCoupon(const std::string &customerId,
                              const std::string &couponCode);
  OperationResult checkout(const CheckoutRequest &request,
                           std::string &outOrderId);

  // === ĐƠN HÀNG ===
  Vector<OrderItemViewModel> getAllOrders();
  Vector<OrderItemViewModel> filterOrders(const std::string &keyword,
                                          int statusFilter = -1,
                                          int paymentFilter = -1,
                                          int typeFilter = -1);
  Vector<OrderItemViewModel>
  getCustomerOrders(const std::string &customerId);
  OrderItemViewModel getOrderById(const std::string &orderId);
  OperationResult updateOrderStatus(const std::string &orderId,
                                    OrderStatus newStatus);
  OperationResult cancelOrder(const std::string &orderId);
  void autoCompleteDeliveredOrders();

  // === HÓA ĐƠN ===
  Vector<InvoiceItemViewModel> getAllInvoices();
  InvoiceItemViewModel getInvoiceById(const std::string &invoiceId);
  OperationResult createInvoiceForOrder(const std::string &orderId,
                                        const std::string &employeeId,
                                        PaymentMethod method);
  OperationResult createPosInvoice(const std::string &customerId,
                                   const std::string &employeeId,
                                   const Vector<CartItemViewModel> &items,
                                   const std::string &discountCode,
                                   PaymentMethod payMethod, double cashGiven,
                                   double &outChange,
                                   std::string &outInvoiceId);

  // === KHÁCH HÀNG ===
  Vector<CustomerItemViewModel>
  getCustomers(const std::string &keyword = "");
  CustomerItemViewModel getCustomerById(const std::string &id);
  OperationResult addCustomer(const CustomerFormRequest &req);
  OperationResult updateCustomer(const CustomerFormRequest &req);
  OperationResult deleteCustomer(const std::string &id);

  // === NHÂN VIÊN ===
  Vector<EmployeeItemViewModel>
  getEmployees(const std::string &keyword = "");
  EmployeeItemViewModel getEmployeeById(const std::string &id);
  OperationResult addEmployee(const EmployeeFormRequest &req);
  OperationResult updateEmployee(const EmployeeFormRequest &req);
  OperationResult deleteEmployee(const std::string &id);

  // === KHO & NHÀ CUNG CẤP ===
  Vector<ProductItemViewModel> getInventory(bool lowStockOnly = false);
  Vector<ProductItemViewModel>
  getProductsBySupplier(const std::string &supplierId);
  Vector<SupplierItemViewModel>
  getSuppliers(const std::string &keyword = "");
  OperationResult addSupplier(const SupplierFormRequest &req);
  OperationResult updateSupplier(const SupplierFormRequest &req);
  OperationResult deleteSupplier(const std::string &id);
  Vector<GoodsReceiptSummaryViewModel> getGoodsReceipts();
  OperationResult createGoodsReceipt(const CreateReceiptRequest &req);

  // === CẤU HÌNH THUẾ VAT & GIẢM GIÁ ===
  double getVatRate() const;
  OperationResult setVatRate(double newRate);

  // === MÃ GIẢM GIÁ ===
  Vector<DiscountItemViewModel> getDiscounts();
  OperationResult addDiscount(const DiscountFormRequest &req);
  OperationResult updateDiscount(const DiscountFormRequest &req);
  OperationResult deleteDiscount(const std::string &id);
  OperationResult validateDiscount(const std::string &code, double orderTotal,
                                   double &outDiscount);
  OperationResult validateDiscountForCustomer(const std::string &code,
                                              double orderTotal,
                                              const std::string &customerId,
                                              double &outDiscount);

  // === TÀI KHOẢN & PHÂN QUYỀN ===
  Vector<AccountItemViewModel> getAccounts();
  OperationResult toggleAccountStatus(const std::string &username);
  OperationResult changeAccountRole(const std::string &username,
                                    RoleType newRole);

  // === BẢO HÀNH ===
  Vector<WarrantyItemViewModel> getWarranties();
  Vector<WarrantyItemViewModel>
  getCustomerWarranties(const std::string &customerId);
  Vector<WarrantyEligibleItemViewModel>
  getEligibleWarrantyItems(const std::string &customerId);
  OperationResult createWarranty(const CreateWarrantyRequest &req);
  OperationResult updateWarrantyStatus(const std::string &id,
                                       WarrantyStatus status,
                                         const std::string& technicianNote = "", const std::string& resolution = "");

  // === THỐNG KÊ & BÁO CÁO ===
  // fromDate/toDate: DD/MM/YYYY, bao gồm cả hai đầu. Để trống = toàn thời gian.
  DashboardStatsViewModel getDashboardStats(const std::string &fromDate = "",
                                            const std::string &toDate = "",
                                            int timelineMode = 0,
                                            int topN = 0);
  OperationResult validateReportRange(const std::string &fromDate,
                                      const std::string &toDate);

  // === XUẤT DỮ LIỆU (.CSV) & HÓA ĐƠN / CHỨNG TỪ (.TXT) ===
  OperationResult exportCustomersCsv(const std::string &filePath,
                                     const std::string &keyword = "");
  OperationResult exportEmployeesCsv(const std::string &filePath,
                                     const std::string &keyword = "");
  OperationResult exportProductsCsv(
      const std::string &filePath,
      const ProductFilterRequest &filter = ProductFilterRequest());
  OperationResult exportSuppliersCsv(const std::string &filePath,
                                     const std::string &keyword = "");
  OperationResult exportDiscountsCsv(const std::string &filePath);
  OperationResult exportOrdersCsv(const std::string &filePath,
                                  const std::string &keyword = "",
                                  int statusFilter = -1,
                                  int paymentFilter = -1,
                                  const std::string &fromDate = "",
                                  const std::string &toDate = "");
  OperationResult exportInvoicesCsv(const std::string &filePath,
                                    const std::string &keyword = "",
                                    const std::string &fromDate = "",
                                    const std::string &toDate = "");
  OperationResult exportGoodsReceiptsCsv(const std::string &filePath,
                                         const std::string &keyword = "",
                                         const std::string &fromDate = "",
                                         const std::string &toDate = "");
  OperationResult exportWarrantiesCsv(const std::string &filePath,
                                      const std::string &keyword = "",
                                      int statusFilter = -1);
  OperationResult exportAccountsCsv(const std::string &filePath);
  OperationResult exportRevenueReportCsv(const std::string &filePath,
                                         const std::string &fromDate = "",
                                         const std::string &toDate = "",
                                         int timelineMode = 0,
                                         int topN = 0);

  OperationResult exportInvoiceTxt(const std::string &filePath,
                                   const std::string &invoiceId);
  OperationResult exportOrderTxt(const std::string &filePath,
                                 const std::string &orderId);
  OperationResult exportGoodsReceiptTxt(const std::string &filePath,
                                        const std::string &receiptId);
  OperationResult exportWarrantyTxt(const std::string &filePath,
                                    const std::string &warrantyId);
};

#endif // APP_CONTROLLER_H
