// ============================================================================
// ORDER SERVICE - Tầng nghiệp vụ quản lý đơn hàng và điều phối tồn kho/voucher
// ----------------------------------------------------------------------------
// Vai trò:
// - Quản lý trọn vòng đời đơn hàng (đặt hàng online, POS tại quầy, duyệt theo
//   hàng đợi FIFO, chuyển trạng thái, hủy đơn và thống kê doanh thu thuần).
// Cấu trúc dữ liệu tự cài đặt sử dụng:
// - Queue<std::string> pendingQueue: hàng đợi FIFO lưu mã đơn hàng PENDING chờ duyệt.
// - HashTable<std::string, int>: tổng hợp O(1) số lượng giữ chỗ và nhu cầu cộng
//   gộp theo từng mã sản phẩm khi kiểm tra tồn kho.
// - Vector: lưu trữ danh sách đơn hàng và các dòng chi tiết OrderDetail.
// Ràng buộc nghiệp vụ cốt lõi:
// - Máy trạng thái đơn hàng (State Machine):
//     PENDING -> CONFIRMED -> PREPARING -> READY_FOR_PICKUP / SHIPPING -> COMPLETED
//     (cho phép chuyển -> CANCELLED từ các trạng thái chưa kết thúc; COMPLETED và
//      CANCELLED là trạng thái cuối bất biến).
// - Giữ chỗ khi PENDING (trừ khỏi tồn khả dụng) vs trừ tồn kho vật lý khi chuyển
//   sang CONFIRMED (cộng gộp trùng mã sản phẩm trước khi kiểm tra).
// - Hủy đơn: hoàn tồn kho vật lý nếu đơn đã qua bước trừ kho (hasStockDeducted)
//   và hoàn trả 1 lượt voucher (DiscountService::releaseUsage).
// - COGS snapshot: chốt giá vốn unitCost từ Phone::importPrice tại thời điểm tạo đơn.
// - Giao dịch đa tệp FileTransaction đảm bảo tính nguyên tử giữa Orders.txt,
//   Products.txt và Discounts.txt; tự động rollback & reload RAM khi có lỗi.
// ============================================================================
#ifndef ORDERSERVICE_H
#define ORDERSERVICE_H

#include "../core/HashTable.h"
#include "../core/Queue.h"
#include "../core/Vector.h"
#include "../models/Order.h"
#include "../repositories/OrderRepository.h"
#include "../utils/IdGenerator.h"
#include "../utils/TransactionCoordinator.h"
#include "DiscountService.h"
#include "PhoneService.h"
#include <iostream>
#include <string>

// Tầng Service: Quản lý vòng đời đơn hàng, hàng đợi duyệt FIFO, máy trạng thái,
// cơ chế giữ chỗ/trừ kho/hoàn kho và giao dịch đa tệp FileTransaction.
class OrderService {
private:
  OrderRepository &orderRepo;
  PhoneService *phoneService;
  DiscountService *discountService;
  Queue<std::string> pendingQueue; // Hàng đợi FIFO lưu orderId các đơn đang ở trạng thái PENDING

  // Dựng lại hàng đợi FIFO từ danh sách đơn PENDING hiện có trong OrderRepository
  void loadPendingQueue();

public:
  OrderService(OrderRepository &oRepo, PhoneService *pService = nullptr,
               DiscountService *dService = nullptr);

  void setPhoneService(PhoneService *pService);
  void setDiscountService(DiscountService *dService);
  Queue<std::string> &getPendingQueue();
  const Vector<Order> &getAllOrders() const;
  OrderRepository& getRepository() { return orderRepo; }
  const OrderRepository& getRepository() const { return orderRepo; }
  // Nạp lại dữ liệu đơn hàng từ tệp và đồng bộ hàng đợi chờ duyệt
  void reload() { orderRepo.loadFromFile(); loadPendingQueue(); }

  Order *getOrderById(const std::string &orderId);
  Vector<Order> getOrdersByCustomer(const std::string &customerId) const;

  // Kiểm tra trạng thái đơn hàng đã đi qua bước trừ tồn kho vật lý hay chưa
  static bool hasStockDeducted(OrderStatus s);
  // Kiểm tra tính hợp lệ của bước chuyển trạng thái theo Máy trạng thái đơn hàng
  static bool isValidTransition(OrderStatus from, OrderStatus to);

  // Tính tổng số lượng đang giữ chỗ (trong các đơn PENDING) của một sản phẩm hoặc toàn bộ kho
  int getReservedStockForPhone(const std::string &phoneId) const;
  HashTable<std::string, int> getReservedStockMap() const;
  // Kiểm tra khách hàng (trừ khách vãng lai WALK-IN) đã dùng mã giảm giá trong đơn chưa hủy hay chưa
  bool hasCustomerUsedDiscountCode(const std::string &customerId,
                                   const std::string &discountCode) const;

  // Tạo đơn hàng mới: kiểm tra tồn kho khả dụng (tồn vật lý - giữ chỗ PENDING),
  // chốt COGS snapshot (unitCost) và đưa vào hàng đợi FIFO nếu ở trạng thái PENDING
  bool createOrder(const Order &order, std::string &errorMessage);
  bool createOrder(const Order &order);

  // Lưu đơn hàng hoàn tất ngay (dùng cho bán hàng POS tại quầy), đồng thời chốt unitCost snapshot
  bool addCompletedOrder(const Order &order, std::string &errorMessage);

  // Chuyển trạng thái cốt lõi (được gọi bên trong FileTransaction đã mở sẵn bởi caller):
  // xử lý trừ kho khi xác nhận, hoàn kho & hoàn voucher khi hủy và ghi trạng thái mới
  bool transitionStatusCore(const std::string &orderId,
                            OrderStatus newStatus,
                            std::string &errorMessage);

  // Duyệt đơn hàng tiếp theo theo nguyên tắc FIFO trong pendingQueue (PENDING -> CONFIRMED)
  bool processNextPendingOrder(Order &processedOrder,
                               std::string &errorMessage);
  bool processNextPendingOrder(Order &processedOrder);

  // Cập nhật trạng thái đơn hàng có bọc giao dịch đa tệp FileTransaction (Orders/Products/Discounts)
  bool updateOrderStatus(const std::string &orderId, OrderStatus newStatus,
                         std::string &errorMessage);

  // Hủy đơn hàng (-> CANCELLED): hoàn kho nếu đã qua CONFIRMED và hoàn trả lượt voucher
  bool cancelOrder(const std::string &orderId, std::string &errorMessage);
  bool cancelOrder(const std::string &orderId);

  // Tính tổng doanh thu thuần (trước VAT, sau chiết khấu) của tất cả đơn COMPLETED
  double calculateTotalRevenue() const;
};

// ================= IMPLEMENTATION =================

inline void OrderService::loadPendingQueue() {
  while (!pendingQueue.isEmpty()) {
    pendingQueue.pop();
  }
  const Vector<Order> &orders = orderRepo.getAllOrders();
  for (int i = 0; i < orders.getSize(); ++i) {
    if (orders[i].getStatus() == OrderStatus::PENDING) {
      pendingQueue.push(orders[i].getID());
    }
  }
}

inline OrderService::OrderService(OrderRepository &oRepo,
                                  PhoneService *pService,
                                  DiscountService *dService)
    : orderRepo(oRepo), phoneService(pService), discountService(dService) {
  loadPendingQueue();
}

inline void OrderService::setPhoneService(PhoneService *pService) {
  phoneService = pService;
}

inline void OrderService::setDiscountService(DiscountService *dService) {
  discountService = dService;
}

inline Queue<std::string> &OrderService::getPendingQueue() { return pendingQueue; }

inline const Vector<Order> &OrderService::getAllOrders() const {
  return orderRepo.getAllOrders();
}

inline Order *OrderService::getOrderById(const std::string &orderId) {
  return orderRepo.findById(orderId);
}

inline Vector<Order>
OrderService::getOrdersByCustomer(const std::string &customerId) const {
  Vector<Order> result;
  const Vector<Order> &orders = orderRepo.getAllOrders();
  for (int i = 0; i < orders.getSize(); ++i) {
    if (orders[i].getCustomerId() == customerId) {
      result.push_back(orders[i]);
    }
  }
  return result;
}

// Các trạng thái từ CONFIRMED trở đi đều đã thực hiện trừ tồn kho vật lý
inline bool OrderService::hasStockDeducted(OrderStatus s) {
  return s == OrderStatus::CONFIRMED ||
         s == OrderStatus::PREPARING ||
         s == OrderStatus::READY_FOR_PICKUP ||
         s == OrderStatus::SHIPPING ||
         s == OrderStatus::COMPLETED;
}

// Máy trạng thái đơn hàng: định nghĩa tập chuyển trạng thái hợp lệ và chặn chuyển từ trạng thái cuối
inline bool OrderService::isValidTransition(OrderStatus from, OrderStatus to) {
  if (from == to) return false;
  switch (from) {
    case OrderStatus::PENDING:
      return to == OrderStatus::CONFIRMED ||
             to == OrderStatus::CANCELLED;
    case OrderStatus::CONFIRMED:
      return to == OrderStatus::PREPARING ||
             to == OrderStatus::READY_FOR_PICKUP ||
             to == OrderStatus::SHIPPING ||
             to == OrderStatus::COMPLETED ||
             to == OrderStatus::CANCELLED;
    case OrderStatus::PREPARING:
      return to == OrderStatus::READY_FOR_PICKUP ||
             to == OrderStatus::SHIPPING ||
             to == OrderStatus::COMPLETED ||
             to == OrderStatus::CANCELLED;
    case OrderStatus::READY_FOR_PICKUP:
    case OrderStatus::SHIPPING:
      return to == OrderStatus::COMPLETED ||
             to == OrderStatus::CANCELLED;
    case OrderStatus::COMPLETED:
    case OrderStatus::CANCELLED:
    default:
      return false;
  }
}

inline int OrderService::getReservedStockForPhone(const std::string &phoneId) const {
  if (phoneId.empty()) return 0;
  int reserved = 0;
  const Vector<Order> &orders = orderRepo.getAllOrders();
  for (int i = 0; i < orders.getSize(); ++i) {
    if (orders[i].getStatus() != OrderStatus::PENDING) continue;
    const Vector<OrderDetail> &details = orders[i].getDetails();
    for (int j = 0; j < details.getSize(); ++j) {
      if (details[j].getPhoneId() == phoneId) {
        reserved += details[j].getQuantity();
      }
    }
  }
  return reserved;
}

inline HashTable<std::string, int> OrderService::getReservedStockMap() const {
  HashTable<std::string, int> reservedMap;
  const Vector<Order> &orders = orderRepo.getAllOrders();
  for (int i = 0; i < orders.getSize(); ++i) {
    if (orders[i].getStatus() != OrderStatus::PENDING) continue;
    const Vector<OrderDetail> &details = orders[i].getDetails();
    for (int j = 0; j < details.getSize(); ++j) {
      reservedMap[details[j].getPhoneId()] += details[j].getQuantity();
    }
  }
  return reservedMap;
}

inline bool OrderService::hasCustomerUsedDiscountCode(const std::string &customerId,
                                                      const std::string &discountCode) const {
  const std::string cid = StringHelper::trim(customerId);
  const std::string code = StringHelper::trim(discountCode);
  if (cid.empty() || cid == "WALK-IN" || code.empty()) {
    return false;
  }
  const Vector<Order> &orders = orderRepo.getAllOrders();
  for (int i = 0; i < orders.getSize(); ++i) {
    if (orders[i].getStatus() == OrderStatus::CANCELLED) continue;
    if (StringHelper::trim(orders[i].getCustomerId()) == cid &&
        StringHelper::trim(orders[i].getDiscountCode()) == code) {
      return true;
    }
  }
  return false;
}

inline bool OrderService::createOrder(const Order &order,
                                      std::string &errorMessage) {
  Order newOrder = order;
  if (newOrder.getID().empty()) {
    Vector<std::string> existingIds;
    const Vector<Order>& orders = orderRepo.getAllOrders();
    for (int i = 0; i < orders.getSize(); ++i) {
      existingIds.push_back(orders[i].getID());
    }
    std::string generatedId;
    const std::string idDate = IdGenerator::currentDateKey();
    if (idDate.empty() ||
        !IdGenerator::nextId("ORD", idDate,
                             existingIds, generatedId, errorMessage)) {
      if (errorMessage.empty()) errorMessage = "Không thể xác định ngày để sinh mã đơn hàng.";
      return false;
    }
    newOrder.setID(generatedId);
  } else if (!IdGenerator::isValidId(newOrder.getID(), "ORD", true)) {
    errorMessage = "Mã đơn hàng phải đúng định dạng ORD-ddmmyyyy-000001.";
    return false;
  }

  if (newOrder.getDetails().getSize() == 0) {
    errorMessage = "Đơn hàng phải có ít nhất một sản phẩm!";
    return false;
  }

  // Kiểm tra tồn kho khả dụng (cộng gộp các dòng trùng mã và trừ lượng giữ chỗ PENDING)
  // đồng thời chốt COGS snapshot (unitCost) tại thời điểm lập đơn
  if (phoneService != nullptr) {
    const HashTable<std::string, int> reservedMap = getReservedStockMap();
    HashTable<std::string, int> reqByPhone;
    Vector<OrderDetail> &details = newOrder.getDetails();
    for (int i = 0; i < details.getSize(); ++i) {
      reqByPhone[details[i].getPhoneId()] += details[i].getQuantity();
    }
    for (int i = 0; i < details.getSize(); ++i) {
      Phone *p = phoneService->getPhoneById(details[i].getPhoneId());
      if (p == nullptr) {
        errorMessage = "Sản phẩm [" + details[i].getPhoneId() + "] không tồn tại!";
        return false;
      }
      const int* resPtr = reservedMap.find(details[i].getPhoneId());
      const int reserved = (resPtr != nullptr) ? *resPtr : 0;
      const int totalReq = reqByPhone[details[i].getPhoneId()];
      const int avail = p->getQuantity() - reserved;
      if (avail < totalReq) {
        errorMessage = "Sản phẩm [" + details[i].getPhoneName() +
                       "] không đủ số lượng tồn kho khả dụng!";
        return false;
      }
      if (!details[i].hasUnitCost()) {
        details[i].setUnitCost(p->getImportPrice());
      }
    }
  }

  if (!orderRepo.addOrder(newOrder)) {
    errorMessage = "Không thể lưu đơn hàng vào hệ thống!";
    return false;
  }

  if (newOrder.getStatus() == OrderStatus::PENDING) {
    pendingQueue.push(newOrder.getID());
  }

  return true;
}

inline bool OrderService::createOrder(const Order &order) {
  std::string err;
  return createOrder(order, err);
}

inline bool OrderService::addCompletedOrder(const Order &order, std::string &errorMessage) {
  Order toSave = order;
  if (phoneService != nullptr) {
    Vector<OrderDetail> &details = toSave.getDetails();
    for (int i = 0; i < details.getSize(); ++i) {
      if (!details[i].hasUnitCost()) {
        Phone *p = phoneService->getPhoneById(details[i].getPhoneId());
        if (p != nullptr) {
          details[i].setUnitCost(p->getImportPrice());
        }
      }
    }
  }
  if (!orderRepo.addOrder(toSave)) {
    errorMessage = "Lỗi khi lưu đơn hàng POS vào cơ sở dữ liệu!";
    return false;
  }
  return true;
}

inline bool OrderService::transitionStatusCore(const std::string &orderId,
                                               OrderStatus newStatus,
                                               std::string &errorMessage) {
  Order *ord = orderRepo.findById(orderId);
  if (ord == nullptr) {
    errorMessage = "Không tìm thấy đơn hàng [" + orderId + "]!";
    return false;
  }

  const OrderStatus oldStatus = ord->getStatus();
  if (oldStatus == OrderStatus::COMPLETED) {
    errorMessage = "Đơn hàng đã hoàn thành, không thể thay đổi trạng thái!";
    return false;
  }
  if (oldStatus == OrderStatus::CANCELLED) {
    errorMessage = "Đơn hàng đã bị hủy, không thể thay đổi trạng thái!";
    return false;
  }
  if (!isValidTransition(oldStatus, newStatus)) {
    errorMessage = "Chuyển trạng thái không hợp lệ từ '" +
                   orderStatusToString(oldStatus) + "' sang '" +
                   orderStatusToString(newStatus) + "'!";
    return false;
  }

  const bool needDeduct = (!hasStockDeducted(oldStatus) && hasStockDeducted(newStatus));
  const bool needRestore = (hasStockDeducted(oldStatus) && newStatus == OrderStatus::CANCELLED);
  const bool needReleaseVoucher =
      (newStatus == OrderStatus::CANCELLED &&
       !StringHelper::trim(ord->getDiscountCode()).empty() &&
       discountService != nullptr);

  // Khi chuyển từ chưa trừ kho -> đã trừ kho (PENDING -> CONFIRMED):
  // kiểm tra tồn kho vật lý toàn bộ đơn (đã cộng gộp trùng mã) trước khi trừ kho
  const Vector<OrderDetail> details = ord->getDetails();
  if (needDeduct && phoneService != nullptr) {
    HashTable<std::string, int> reqByPhone;
    for (int i = 0; i < details.getSize(); ++i) {
      reqByPhone[details[i].getPhoneId()] += details[i].getQuantity();
    }
    for (int i = 0; i < details.getSize(); ++i) {
      const int totalReq = reqByPhone[details[i].getPhoneId()];
      if (!phoneService->hasStock(details[i].getPhoneId(), totalReq)) {
        errorMessage = "Sản phẩm [" + details[i].getPhoneName() +
                       "] không đủ số lượng tồn kho vật lý để xác nhận đơn!";
        return false;
      }
    }
    for (int i = 0; i < details.getSize(); ++i) {
      std::string stockErr;
      if (!phoneService->updateStock(details[i].getPhoneId(),
                                     -details[i].getQuantity(),
                                     stockErr)) {
        errorMessage = "Lỗi khi trừ kho sản phẩm [" + details[i].getPhoneName() + "]: " + stockErr;
        return false;
      }
    }
  }

  // Hoàn lại tồn kho vật lý nếu hủy đơn đã từng được xác nhận (đã trừ kho)
  if (needRestore && phoneService != nullptr) {
    for (int i = 0; i < details.getSize(); ++i) {
      std::string stockErr;
      if (!phoneService->updateStock(details[i].getPhoneId(),
                                     details[i].getQuantity(),
                                     stockErr)) {
        errorMessage = "Lỗi khi hoàn kho sản phẩm [" + details[i].getPhoneName() + "]: " + stockErr;
        return false;
      }
    }
  }

  // Hoàn trả 1 lượt sử dụng voucher nếu hủy đơn có áp dụng mã giảm giá
  if (needReleaseVoucher) {
    std::string discErr;
    if (!discountService->releaseUsage(ord->getDiscountCode(), discErr)) {
      errorMessage = !discErr.empty() ? discErr : "Lỗi khi hoàn trả lượt sử dụng voucher!";
      return false;
    }
  }

  ord->setStatus(newStatus);
  if (!orderRepo.updateOrder(*ord)) {
    ord->setStatus(oldStatus);
    errorMessage = "Lỗi khi lưu trạng thái đơn hàng vào cơ sở dữ liệu!";
    return false;
  }

  loadPendingQueue();
  return true;
}

inline bool OrderService::processNextPendingOrder(Order &processedOrder,
                                                  std::string &errorMessage) {
  std::string targetId;
  while (!pendingQueue.isEmpty()) {
    std::string frontId = pendingQueue.front();
    pendingQueue.pop();
    Order *ord = orderRepo.findById(frontId);
    if (ord != nullptr && ord->getStatus() == OrderStatus::PENDING) {
      targetId = ord->getID();
      break;
    }
  }

  if (targetId.empty()) {
    errorMessage = "Hàng đợi rỗng hoặc không có đơn hàng nào đang chờ duyệt!";
    return false;
  }

  if (!updateOrderStatus(targetId, OrderStatus::CONFIRMED, errorMessage)) {
    loadPendingQueue();
    return false;
  }

  Order *updated = orderRepo.findById(targetId);
  if (updated != nullptr) {
    processedOrder = *updated;
  }
  return true;
}

inline bool OrderService::processNextPendingOrder(Order &processedOrder) {
  std::string err;
  return processNextPendingOrder(processedOrder, err);
}

inline bool OrderService::updateOrderStatus(const std::string& orderId,
                                            OrderStatus newStatus,
                                            std::string& errorMessage) {
  Order* ord = orderRepo.findById(orderId);
  if (ord == nullptr) {
    errorMessage = "Không tìm thấy đơn hàng [" + orderId + "]!";
    return false;
  }
  const OrderStatus oldStatus = ord->getStatus();
  if (oldStatus == OrderStatus::COMPLETED) {
    errorMessage = "Đơn hàng đã hoàn thành, không thể thay đổi trạng thái!";
    return false;
  }
  if (oldStatus == OrderStatus::CANCELLED) {
    errorMessage = "Đơn hàng đã bị hủy, không thể thay đổi trạng thái!";
    return false;
  }
  if (!isValidTransition(oldStatus, newStatus)) {
    errorMessage = "Chuyển trạng thái không hợp lệ từ '" +
                   orderStatusToString(oldStatus) + "' sang '" +
                   orderStatusToString(newStatus) + "'!";
    return false;
  }

  const bool needDeduct = (!hasStockDeducted(oldStatus) && hasStockDeducted(newStatus));
  const bool needRestore = (hasStockDeducted(oldStatus) && newStatus == OrderStatus::CANCELLED);
  const bool needReleaseVoucher =
      (newStatus == OrderStatus::CANCELLED &&
       !StringHelper::trim(ord->getDiscountCode()).empty() &&
       discountService != nullptr);

  // Mở giao dịch đa tệp FileTransaction bao phủ các tệp bị tác động (Orders, Products, Discounts)
  // để đảm bảo tất cả cùng thành công hoặc đồng bộ hoàn nguyên cả tệp lẫn RAM khi có lỗi
  FileTransaction tx;
  tx.addParticipant(orderRepo.getFilePath());
  if ((needDeduct || needRestore) && phoneService != nullptr) {
    tx.addParticipant(phoneService->getRepository().getFilePath());
  }
  if (needReleaseVoucher) {
    tx.addParticipant(discountService->getRepository().getFilePath());
  }
  tx.onRollback([this, needDeduct, needRestore, needReleaseVoucher]() {
    this->reload();
    if ((needDeduct || needRestore) && this->phoneService != nullptr) {
      this->phoneService->reload();
    }
    if (needReleaseVoucher && this->discountService != nullptr) {
      this->discountService->reload();
    }
  });

  if (!tx.begin()) {
    errorMessage = "Không thể khởi tạo giao dịch cập nhật trạng thái đơn hàng!";
    return false;
  }

  if (!transitionStatusCore(orderId, newStatus, errorMessage)) {
    tx.rollback();
    return false;
  }

  if (!tx.commit()) {
    tx.rollback();
    errorMessage = "Lỗi khi xác nhận giao dịch cập nhật trạng thái đơn hàng!";
    return false;
  }
  return true;
}

inline bool OrderService::cancelOrder(const std::string &orderId,
                                      std::string &errorMessage) {
  return updateOrderStatus(orderId, OrderStatus::CANCELLED, errorMessage);
}

inline bool OrderService::cancelOrder(const std::string &orderId) {
  std::string err;
  return cancelOrder(orderId, err);
}

inline double OrderService::calculateTotalRevenue() const {
  double revenue = 0.0;
  const Vector<Order> &orders = orderRepo.getAllOrders();
  for (int i = 0; i < orders.getSize(); ++i) {
    if (orders[i].getStatus() == OrderStatus::COMPLETED) {
      revenue += orders[i].calculateNetRevenue();
    }
  }
  return revenue;
}

#endif // ORDERSERVICE_H
