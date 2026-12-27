// ============================================================================
// INVOICE SERVICE - Tầng nghiệp vụ quản lý hóa đơn thanh toán
// ----------------------------------------------------------------------------
// Vai trò:
// - Xuất hóa đơn từ đơn hàng đã xác nhận/hoàn tất, liên kết khách hàng và nhân
//   viên lập hóa đơn, đồng thời cung cấp các thao tác tra cứu và quản trị hóa đơn.
// Cấu trúc dữ liệu tự cài đặt sử dụng:
// - Vector: lưu trữ và lọc danh sách hóa đơn, chi tiết đơn hàng khi sinh mã và
//   truy vấn theo khách hàng/nhân viên.
// Ràng buộc nghiệp vụ cốt lõi:
// - Quan hệ 1-1: mỗi đơn hàng chỉ được xuất tối đa 1 hóa đơn (one invoice per order).
// - Chỉ cho phép xuất hóa đơn từ đơn hàng ở trạng thái CONFIRMED hoặc COMPLETED.
// - Tiền chiết khấu không âm và không vượt quá tổng tạm tính (subtotal) đơn hàng.
// - Kế thừa nguyên vẹn chi tiết kèm COGS snapshot (unitCost) và cấu hình thuế VAT
//   từ Order (chứng từ cũ pre-VAT giữ nguyên vatApplied = false, không tính lại VAT).
// ============================================================================
#ifndef INVOICESERVICE_H
#define INVOICESERVICE_H

#include "../core/Vector.h"
#include "../models/Invoice.h"
#include "../models/Order.h"
#include "../repositories/InvoiceRepository.h"
#include "../repositories/OrderRepository.h"
#include "../utils/AppClock.h"
#include "../utils/IdGenerator.h"
#include "../utils/PricingCalculator.h"
#include "../utils/StringHelper.h"
#include "Check.h"
#include <cmath>
#include <iostream>
#include <string>


// Tầng Service: Nghiệp vụ xuất, tra cứu và quản lý hóa đơn thanh toán.
// Ràng buộc chính: một đơn hàng tối đa một hóa đơn; chỉ xuất từ đơn CONFIRMED/COMPLETED.
class InvoiceService {
private:
  InvoiceRepository &invoiceRepo;
  OrderRepository &orderRepo;

  // Sinh mã hóa đơn mới theo định dạng INV-ddmmyyyy-000001
  bool generateInvoiceId(std::string &id, std::string &errorMessage) const;

public:
  InvoiceService(InvoiceRepository &iRepo, OrderRepository &oRepo);

  const Vector<Invoice> &getAll() const;
  InvoiceRepository &getRepository() { return invoiceRepo; }
  const InvoiceRepository &getRepository() const { return invoiceRepo; }
  // Nạp lại danh sách hóa đơn từ tệp lưu trữ
  void reload() { invoiceRepo.loadFromFile(); }

  // Tra cứu hóa đơn theo mã hóa đơn hoặc theo mã đơn hàng gắn kết
  Invoice *getById(const std::string &invoiceId);
  Invoice *getByOrderId(const std::string &orderId);

  // Lọc danh sách hóa đơn theo mã khách hàng hoặc mã nhân viên lập hóa đơn
  Vector<Invoice> getByCustomerId(const std::string &customerId) const;
  Vector<Invoice> getByEmployeeId(const std::string &employeeId) const;

  // ==== NGHIỆP VỤ CỐT LÕI ====

  // Xuất hóa đơn từ đơn hàng đã xác nhận/hoàn tất:
  //   - orderId tồn tại và đang ở trạng thái CONFIRMED hoặc COMPLETED
  //   - Mỗi orderId chỉ được xuất tối đa 1 hóa đơn
  //   - employeeId không rỗng; discountAmount hợp lệ trong [0, subtotal]
  //   - Kế thừa unitCost snapshot và thông số VAT từ đơn hàng gốc
  bool createInvoiceFromOrder(const std::string &orderId,
                              const std::string &employeeId,
                              PaymentMethod payMethod, double discountAmount,
                              std::string &errorMessage);

  bool createInvoiceFromOrder(const std::string &orderId,
                              const std::string &employeeId,
                              PaymentMethod payMethod, double discountAmount);

  // Xóa hóa đơn theo mã (thao tác quản trị nhạy cảm, chỉ dành cho quyền Admin)
  bool deleteInvoice(const std::string &invoiceId, std::string &errorMessage);
};

// ================= IMPLEMENTATION =================

inline bool InvoiceService::generateInvoiceId(std::string &id,
                                              std::string &errorMessage) const {
  Vector<std::string> existingIds;
  const Vector<Invoice> &list = invoiceRepo.getAll();
  for (int i = 0; i < list.getSize(); ++i) {
    existingIds.push_back(list[i].getID());
  }
  const std::string idDate = IdGenerator::currentDateKey();
  if (idDate.empty()) {
    errorMessage = "Không thể xác định ngày để sinh mã hóa đơn.";
    return false;
  }
  return IdGenerator::nextId("INV", idDate, existingIds, id, errorMessage);
}

inline InvoiceService::InvoiceService(InvoiceRepository &iRepo,
                                      OrderRepository &oRepo)
    : invoiceRepo(iRepo), orderRepo(oRepo) {}

inline const Vector<Invoice> &InvoiceService::getAll() const {
  return invoiceRepo.getAll();
}

inline Invoice *InvoiceService::getById(const std::string &invoiceId) {
  return invoiceRepo.findById(invoiceId);
}

inline Invoice *InvoiceService::getByOrderId(const std::string &orderId) {
  return invoiceRepo.findByOrderId(orderId);
}

inline Vector<Invoice>
InvoiceService::getByCustomerId(const std::string &customerId) const {
  return invoiceRepo.findByCustomerId(customerId);
}

inline Vector<Invoice>
InvoiceService::getByEmployeeId(const std::string &employeeId) const {
  return invoiceRepo.findByEmployeeId(employeeId);
}

// Tạo hóa đơn từ đơn hàng đã xác nhận/hoàn tất theo 5 quy tắc nghiệp vụ:
//  1. orderId không rỗng và tồn tại trong hệ thống
//  2. Trạng thái đơn là CONFIRMED hoặc COMPLETED
//  3. Chưa từng xuất hóa đơn cho orderId này (quan hệ 1-1)
//  4. employeeId không rỗng
//  5. discountAmount nằm trong khoảng [0, subtotal] của đơn hàng
inline bool InvoiceService::createInvoiceFromOrder(
    const std::string &orderId, const std::string &employeeId,
    PaymentMethod payMethod, double discountAmount, std::string &errorMessage) {
  // R1: orderId hợp lệ
  if (orderId.empty()) {
    errorMessage = "Ma don hang khong duoc de trong!";
    return false;
  }

  Order *order = orderRepo.findById(orderId);
  if (order == nullptr) {
    errorMessage = "Khong tim thay don hang [" + orderId + "]!";
    return false;
  }

  // R2: Trạng thái đơn phải phù hợp
  if (order->getStatus() != OrderStatus::CONFIRMED &&
      order->getStatus() != OrderStatus::COMPLETED) {
    errorMessage =
        "Chi co the xuat hoa don cho don hang da xac nhan hoac hoan tat!";
    return false;
  }

  // R3: Kiểm tra đơn hàng chưa có hóa đơn
  if (invoiceRepo.findByOrderId(orderId) != nullptr) {
    errorMessage = "Don hang [" + orderId + "] da duoc xuat hoa don truoc do!";
    return false;
  }

  // R4: employeeId không rỗng
  if (employeeId.empty()) {
    errorMessage = "Ma nhan vien khong duoc de trong!";
    return false;
  }

  // R5: discountAmount hợp lệ
  if (discountAmount < 0) {
    errorMessage = "So tien chiet khau khong duoc am!";
    return false;
  }

  double subtotal = order->calculateSubtotal();
  if (discountAmount > subtotal) {
    errorMessage = "So tien chiet khau khong the vuot gia tri don hang!";
    return false;
  }

  // Tạo hóa đơn từ đơn hàng (kế thừa details kèm unitCost snapshot và VAT từ Order;
  // chứng từ cũ pre-VAT giữ nguyên vatApplied = false, KHÔNG tính lại VAT)
  std::string invId;
  if (!generateInvoiceId(invId, errorMessage))
    return false;
  Invoice inv(invId, orderId, order->getCustomerId(), employeeId, payMethod,
              order->getDetails(), discountAmount, order->getDiscountCode());
  inv.setCreateTime(AppClock::now());

  if (order->isVatApplied()) {
    if (std::fabs(discountAmount - order->getDiscountAmount()) < 0.5) {
      inv.setDiscountAmount(order->getDiscountAmount());
      inv.setVat(order->getVatRate(), order->getVatAmount(), true);
    } else {
      PricingBreakdown pb = PricingCalculator::computeFromDiscountAmount(
          subtotal, discountAmount, order->getVatRate());
      inv.setDiscountAmount(pb.discountAmount);
      inv.setVat(pb.vatRate, pb.vatAmount, true);
    }
  } else {
    inv.setVat(0.0, 0.0, false);
  }

  if (!invoiceRepo.addInvoice(inv)) {
    errorMessage = "Loi khi luu hoa don vao co so du lieu!";
    return false;
  }

  errorMessage = "Xuat hoa don [" + invId + "] thanh cong!";
  return true;
}

inline bool InvoiceService::createInvoiceFromOrder(
    const std::string &orderId, const std::string &employeeId,
    PaymentMethod payMethod, double discountAmount) {
  std::string err;
  return createInvoiceFromOrder(orderId, employeeId, payMethod, discountAmount,
                                err);
}

// Xóa hóa đơn theo mã (cần cân nhắc chặt chẽ chính sách kế toán khi dùng thực tế)
inline bool InvoiceService::deleteInvoice(const std::string &invoiceId,
                                          std::string &errorMessage) {
  if (invoiceRepo.findById(invoiceId) == nullptr) {
    errorMessage = "Khong tim thay hoa don [" + invoiceId + "] de xoa!";
    return false;
  }
  if (!invoiceRepo.deleteInvoice(invoiceId)) {
    errorMessage = "Loi khi xoa hoa don!";
    return false;
  }
  errorMessage = "Xoa hoa don thanh cong!";
  return true;
}

#endif // INVOICESERVICE_H
