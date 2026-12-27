/*
 * Tệp: Order.h
 * Vai trò OOP: Mô hình Đơn hàng bán lẻ gồm 3 lớp hợp thành:
 *              - `ShippingInfo`: Value Object chứa thông tin người nhận và địa chỉ giao hàng.
 *              - `OrderDetail`: dòng chi tiết sản phẩm (dùng chung cho `Order`, `Invoice`,
 *                `ImportReceipt`), lưu bản chụp (snapshot) `phoneName`, `unitPrice` và
 *                `unitCost` tại thời điểm giao dịch để bảo toàn lịch sử doanh thu/giá vốn.
 *              - `Order`: thực thể đơn hàng hợp thành `ShippingInfo`, `Vector<OrderDetail>`
 *                và `DateTime`, hỗ trợ tính giá/VAT qua `PricingCalculator`.
 * Định dạng tệp `Orders.txt` (chuẩn v3 gồm 14 cột phân tách bằng '|', tương thích ngược v1/v2):
 *   id|customerId|deliveryMethod|paymentMethod|status|orderTime|discountAmount|receiverName|phone|address|details|discountCode|vatRate|vatAmount
 *   Trong đó `details` có dạng `phoneId,phoneName,quantity,unitPrice,unitCost;...`
 *   và bản ghi cũ chưa áp VAT lưu cờ `LEGACY|0` ở hai cột cuối (`vatApplied = false`).
 */
#ifndef ORDER_H
#define ORDER_H

#include <string>
#include "Common.h"
#include "Phone.h"
#include "../utils/AppClock.h"
#include "../utils/DateTime.h"
#include "../utils/PricingCalculator.h"
#include "../utils/TextCodec.h"
#include "../core/Vector.h"

// Thông tin người nhận và địa chỉ giao hàng (hợp thành trong Order)
class ShippingInfo {
private:
    std::string receiverName; // Tên người nhận hàng
    std::string phoneNumber;  // Số điện thoại liên hệ của người nhận
    std::string address;      // Địa chỉ giao hàng

public:
    ShippingInfo(); // Hàm dựng mặc định tạo thông tin giao hàng rỗng
    ShippingInfo(std::string name, std::string phone, std::string addr); // Hàm dựng khởi tạo đầy đủ thông tin giao nhận

    std::string getReceiverName() const; // Lấy tên người nhận
    std::string getPhoneNumber() const;  // Lấy số điện thoại người nhận
    std::string getAddress() const;      // Lấy địa chỉ giao hàng

    void setReceiverName(const std::string& name); // Cập nhật tên người nhận
    void setPhoneNumber(const std::string& phone); // Cập nhật số điện thoại người nhận
    void setAddress(const std::string& addr);      // Cập nhật địa chỉ giao hàng
};

// Dòng chi tiết sản phẩm trong giao dịch (dùng chung trong Order, Invoice, ImportReceipt)
// Lưu snapshot unitPrice và unitCost tại thời điểm phát sinh để tránh sai lệch báo cáo khi giá sản phẩm thay đổi về sau.
class OrderDetail {
private:
    std::string phoneId;   // Mã sản phẩm điện thoại
    std::string phoneName; // Tên sản phẩm chụp tại thời điểm giao dịch
    int quantity;          // Số lượng sản phẩm
    double unitPrice;      // Đơn giá bán (hoặc đơn giá nhập khi dùng trong ImportReceipt) chụp tại thời điểm giao dịch
    double unitCost;       // Giá vốn snapshot tại thời điểm bán (-1.0 với bản ghi cũ chưa lưu giá vốn)

public:
    OrderDetail(); // Hàm dựng mặc định (unitCost = -1.0)
    OrderDetail(std::string id, std::string name, int qty, double price, double cost = -1.0); // Hàm dựng khởi tạo dòng chi tiết kèm snapshot giá bán/giá vốn

    std::string getPhoneId() const;   // Lấy mã sản phẩm
    std::string getPhoneName() const; // Lấy tên sản phẩm snapshot
    int getQuantity() const;          // Lấy số lượng
    double getUnitPrice() const;      // Lấy đơn giá snapshot
    double getUnitCost() const;       // Lấy giá vốn snapshot (-1.0 nếu dữ liệu cũ chưa có)
    bool hasUnitCost() const;         // Kiểm tra bản ghi có giá vốn snapshot hợp lệ (>= 0) hay không

    void setQuantity(int q);   // Cập nhật số lượng
    void setUnitPrice(double p); // Cập nhật đơn giá
    void setUnitCost(double c);  // Cập nhật giá vốn snapshot

    double getSubtotal() const;  // Tính thành tiền bán của dòng hàng (unitPrice * quantity)
    double getTotalCost() const; // Tính tổng giá vốn của dòng hàng (trả về 0 nếu chưa có unitCost)
};

// Thực thể đơn hàng bán lẻ (hợp thành ShippingInfo, danh sách OrderDetail và DateTime)
class Order {
private:
    std::string id;                  // Mã đơn hàng
    std::string customerId;          // Mã khách hàng đặt hàng
    DeliveryMethod deliveryMethod;   // Hình thức nhận hàng (nhận tại quầy / giao tận nơi)
    PaymentMethod paymentMethod;     // Phương thức thanh toán
    Vector<OrderDetail> details;     // Danh sách dòng sản phẩm trong đơn
    ShippingInfo shippingInfo;       // Thông tin giao nhận hàng
    OrderStatus status;              // Trạng thái hiện tại trong vòng đời đơn hàng
    DateTime orderTime;              // Thời điểm khởi tạo đơn hàng
    double discountAmount;           // Số tiền giảm giá đã áp dụng (trước VAT)
    std::string discountCode;        // Mã giảm giá đã sử dụng (nếu có)
    double vatRate;                  // Thuế suất VAT áp dụng
    double vatAmount;                // Số tiền thuế VAT đã tính
    bool vatApplied;                 // true: đơn v3 có áp dụng VAT; false: đơn cũ (LEGACY) không tính VAT

public:
    Order(); // Hàm dựng mặc định ở trạng thái PENDING
    Order(std::string id, std::string customerId, DeliveryMethod deliv, 
          PaymentMethod pay, ShippingInfo ship, std::string discCode = ""); // Hàm dựng khởi tạo đơn hàng mới

    // Truy xuất thông tin đơn hàng và thuế VAT
    std::string getID() const;                     // Lấy mã đơn hàng
    std::string getCustomerId() const;             // Lấy mã khách hàng
    DeliveryMethod getDeliveryMethod() const;      // Lấy hình thức nhận hàng
    PaymentMethod getPaymentMethod() const;        // Lấy phương thức thanh toán
    const Vector<OrderDetail>& getDetails() const; // Lấy danh sách chi tiết (chỉ đọc)
    Vector<OrderDetail>& getDetails();             // Lấy danh sách chi tiết để chỉnh sửa
    ShippingInfo getShippingInfo() const;          // Lấy thông tin giao hàng
    OrderStatus getStatus() const;                 // Lấy trạng thái đơn hàng
    DateTime getOrderTime() const;                 // Lấy thời điểm đặt hàng
    double getDiscountAmount() const;              // Lấy số tiền giảm giá
    std::string getDiscountCode() const;           // Lấy mã giảm giá đã áp dụng
    double getVatRate() const;                     // Lấy thuế suất VAT
    double getVatAmount() const;                   // Lấy số tiền VAT
    bool isVatApplied() const;                     // Kiểm tra đơn có ghi nhận VAT hay không
    bool isLegacyNoVat() const;                    // Kiểm tra đơn thuộc dữ liệu cũ (LEGACY) không áp VAT

    // Cập nhật thông tin đơn hàng
    void setID(const std::string& orderId);                     // Cập nhật mã đơn hàng
    void setCustomerId(const std::string& custId);              // Cập nhật mã khách hàng
    void setStatus(OrderStatus s);                              // Cập nhật trạng thái xử lý đơn
    void setDiscountAmount(double d);                           // Cập nhật số tiền giảm giá
    void setDiscountCode(const std::string& code);              // Cập nhật mã giảm giá
    void setOrderTime(const DateTime& dt);                      // Cập nhật thời điểm đặt hàng
    void setVat(double rate, double amount, bool applied = true); // Thiết lập thuế suất, tiền VAT và cờ áp dụng
    void setDeliveryMethod(DeliveryMethod m);                   // Cập nhật hình thức nhận hàng
    void setPaymentMethod(PaymentMethod p);                     // Cập nhật phương thức thanh toán
    void setShippingInfo(const ShippingInfo& s);                // Cập nhật thông tin giao hàng

    // Nghiệp vụ tính tiền và chuyển trạng thái đơn hàng
    void addDetail(const OrderDetail& detail);  // Thêm một dòng sản phẩm vào đơn hàng
    double calculateSubtotal() const;           // Tính tổng tiền hàng trước giảm giá và VAT
    double calculateNetRevenue() const;         // Tính doanh thu thuần sau giảm giá (chưa gồm VAT)
    double calculateTotal() const;              // Tính tổng thanh toán cuối cùng (sau giảm giá + VAT nếu có)
    PricingBreakdown getPricingBreakdown() const; // Trả về bảng phân rã đầy đủ tiền hàng, giảm giá, VAT và tổng cộng
    void confirm();                             // Chuyển trạng thái đơn sang CONFIRMED
    void cancel();                              // Chuyển trạng thái đơn sang CANCELLED

    // Tuần tự hóa chuẩn v3 (14 cột) vào Orders.txt; đơn không áp VAT ghi cờ LEGACY|0
    std::string toFileString() const;
    // Factory Method: đọc dòng từ Orders.txt với tương thích ngược v1/v2/v3
    static Order fromFileLine(const std::string& line);
};

// ================= CÀI ĐẶT LỚP SHIPPINGINFO =================

inline ShippingInfo::ShippingInfo() : receiverName(""), phoneNumber(""), address("") {}

inline ShippingInfo::ShippingInfo(std::string name, std::string phone, std::string addr)
    : receiverName(name), phoneNumber(phone), address(addr) {}

inline std::string ShippingInfo::getReceiverName() const { return receiverName; }
inline std::string ShippingInfo::getPhoneNumber() const { return phoneNumber; }
inline std::string ShippingInfo::getAddress() const { return address; }

inline void ShippingInfo::setReceiverName(const std::string& name) { receiverName = name; }
inline void ShippingInfo::setPhoneNumber(const std::string& phone) { phoneNumber = phone; }
inline void ShippingInfo::setAddress(const std::string& addr) { address = addr; }

// ================= CÀI ĐẶT LỚP ORDERDETAIL =================

inline OrderDetail::OrderDetail()
    : phoneId(""), phoneName(""), quantity(0), unitPrice(0.0), unitCost(-1.0) {}

inline OrderDetail::OrderDetail(std::string id, std::string name, int qty, double price, double cost)
    : phoneId(id), phoneName(name), quantity(qty), unitPrice(price), unitCost(cost) {}

inline std::string OrderDetail::getPhoneId() const { return phoneId; }
inline std::string OrderDetail::getPhoneName() const { return phoneName; }
inline int OrderDetail::getQuantity() const { return quantity; }
inline double OrderDetail::getUnitPrice() const { return unitPrice; }
inline double OrderDetail::getUnitCost() const { return unitCost; }
inline bool OrderDetail::hasUnitCost() const { return unitCost >= 0.0; }

inline void OrderDetail::setQuantity(int q) { quantity = q; }
inline void OrderDetail::setUnitPrice(double p) { unitPrice = p; }
inline void OrderDetail::setUnitCost(double c) { unitCost = c; }

inline double OrderDetail::getSubtotal() const {
    return unitPrice * quantity;
}

inline double OrderDetail::getTotalCost() const {
    return (unitCost >= 0.0) ? (unitCost * quantity) : 0.0;
}

// ================= CÀI ĐẶT LỚP ORDER =================

inline Order::Order() 
    : id(""), customerId(""), deliveryMethod(DeliveryMethod::PICKUP),
      paymentMethod(PaymentMethod::CASH), status(OrderStatus::PENDING),
      orderTime(AppClock::now()), discountAmount(0.0), discountCode(""),
      vatRate(0.0), vatAmount(0.0), vatApplied(false) {}

inline Order::Order(std::string id, std::string customerId, DeliveryMethod deliv, 
                    PaymentMethod pay, ShippingInfo ship, std::string discCode)
    : id(id), customerId(customerId), deliveryMethod(deliv),
      paymentMethod(pay), shippingInfo(ship),
      status(OrderStatus::PENDING), orderTime(AppClock::now()),
      discountAmount(0.0), discountCode(discCode),
      vatRate(0.0), vatAmount(0.0), vatApplied(false) {}

inline std::string Order::getID() const { return id; }
inline std::string Order::getCustomerId() const { return customerId; }
inline DeliveryMethod Order::getDeliveryMethod() const { return deliveryMethod; }
inline PaymentMethod Order::getPaymentMethod() const { return paymentMethod; }
inline const Vector<OrderDetail>& Order::getDetails() const { return details; }
inline Vector<OrderDetail>& Order::getDetails() { return details; }
inline ShippingInfo Order::getShippingInfo() const { return shippingInfo; }
inline OrderStatus Order::getStatus() const { return status; }
inline DateTime Order::getOrderTime() const { return orderTime; }
inline double Order::getDiscountAmount() const { return discountAmount; }
inline std::string Order::getDiscountCode() const { return discountCode; }
inline double Order::getVatRate() const { return vatRate; }
inline double Order::getVatAmount() const { return vatAmount; }
inline bool Order::isVatApplied() const { return vatApplied; }
inline bool Order::isLegacyNoVat() const { return !vatApplied; }

inline void Order::setID(const std::string& orderId) { id = orderId; }
inline void Order::setCustomerId(const std::string& custId) { customerId = custId; }
inline void Order::setStatus(OrderStatus s) { status = s; }
inline void Order::setDiscountAmount(double d) { discountAmount = d; }
inline void Order::setDiscountCode(const std::string& code) { discountCode = code; }
inline void Order::setOrderTime(const DateTime& dt) { orderTime = dt; }
// Chuẩn hóa thuế suất và tiền VAT khi vatApplied = true; đặt về 0 nếu là đơn LEGACY không áp VAT
inline void Order::setVat(double rate, double amount, bool applied) {
    vatApplied = applied;
    if (applied) {
        vatRate = PricingCalculator::sanitizeVatRate(rate);
        vatAmount = (amount >= 0.0) ? amount : 0.0;
    } else {
        vatRate = 0.0;
        vatAmount = 0.0;
    }
}
inline void Order::setDeliveryMethod(DeliveryMethod m) { deliveryMethod = m; }
inline void Order::setPaymentMethod(PaymentMethod p) { paymentMethod = p; }
inline void Order::setShippingInfo(const ShippingInfo& s) { shippingInfo = s; }

inline void Order::addDetail(const OrderDetail& detail) {
    details.push_back(detail);
}

inline double Order::calculateSubtotal() const {
    double subtotal = 0.0;
    for (int i = 0; i < details.getSize(); ++i) {
        subtotal += details[i].getSubtotal();
    }
    return subtotal;
}

inline double Order::calculateNetRevenue() const {
    return PricingCalculator::computeNetRevenue(calculateSubtotal(), discountAmount);
}

inline PricingBreakdown Order::getPricingBreakdown() const {
    return PricingCalculator::fromStored(
        calculateSubtotal(), discountAmount, vatRate, vatAmount, vatApplied);
}

inline double Order::calculateTotal() const {
    return getPricingBreakdown().grandTotal;
}

inline void Order::confirm() {
    status = OrderStatus::CONFIRMED;
}

inline void Order::cancel() {
    status = OrderStatus::CANCELLED;
}

// Xuất dòng chuẩn v3 cho Orders.txt (14 cột):
// id|customerId|deliveryMethod|paymentMethod|status|orderTime|discountAmount|receiverName|phone|address|details|discountCode|vatRate|vatAmount
// Cột details: phoneId,phoneName,quantity,unitPrice,unitCost;... (unitCost = -1 nếu chưa có)
inline std::string Order::toFileString() const {
    std::string line = TextCodec::escapeField(id) + "|" +
        TextCodec::escapeField(customerId) + "|" +
        std::to_string(static_cast<int>(deliveryMethod)) + "|" +
        std::to_string(static_cast<int>(paymentMethod)) + "|" +
        std::to_string(static_cast<int>(status)) + "|" +
        orderTime.toString() + "|" +
        StringHelper::formatMoneyDisk(discountAmount) + "|" +
        TextCodec::escapeField(shippingInfo.getReceiverName()) + "|" +
        TextCodec::escapeField(shippingInfo.getPhoneNumber()) + "|" +
        TextCodec::escapeField(shippingInfo.getAddress()) + "|";
    for (int i = 0; i < details.getSize(); ++i) {
        std::string costStr = details[i].hasUnitCost()
            ? StringHelper::formatMoneyDisk(details[i].getUnitCost())
            : "-1";
        line += TextCodec::escapeSubField(details[i].getPhoneId()) + "," +
                TextCodec::escapeSubField(details[i].getPhoneName()) + "," +
                std::to_string(details[i].getQuantity()) + "," +
                StringHelper::formatMoneyDisk(details[i].getUnitPrice()) + "," +
                costStr;
        if (i < details.getSize() - 1) line += ";";
    }
    line += "|" + TextCodec::escapeField(discountCode);
    if (vatApplied) {
        line += "|" + PricingCalculator::formatVatRateDisk(vatRate) +
                "|" + StringHelper::formatMoneyDisk(vatAmount);
    } else {
        line += "|LEGACY|0";
    }
    return line;
}

// Factory Method: đọc dòng từ Orders.txt, tương thích ngược v1 (11 cột), v2 (12 cột), v3 (14 cột kèm VAT)
inline Order Order::fromFileLine(const std::string& line) {
    Vector<std::string> parts = TextCodec::splitFields(line, '|');
    if (parts.getSize() < 11) return Order(); // Dòng thiếu cột tối thiểu

    Order o;
    o.setID(StringHelper::trim(TextCodec::unescape(parts[0])));
    o.setCustomerId(StringHelper::trim(TextCodec::unescape(parts[1])));
    
    try {
        int deliv = std::stoi(StringHelper::trim(parts[2]));
        int pay   = std::stoi(StringHelper::trim(parts[3]));
        int stat  = std::stoi(StringHelper::trim(parts[4]));
        o.setDeliveryMethod(static_cast<DeliveryMethod>(deliv));
        o.setPaymentMethod(static_cast<PaymentMethod>(pay));
        o.setStatus(static_cast<OrderStatus>(stat));
        o.setDiscountAmount(StringHelper::parsePrice(parts[6]));
    } catch (...) {
        return Order(); // Dữ liệu số không hợp lệ
    }

    o.setOrderTime(DateTime::fromString(StringHelper::trim(parts[5])));

    ShippingInfo ship(
        TextCodec::unescape(parts[7]),
        StringHelper::trim(TextCodec::unescape(parts[8])),
        TextCodec::unescape(parts[9])
    );
    o.setShippingInfo(ship);

    // Cột 12 (chỉ số 11): mã giảm giá discountCode (từ v2 trở đi)
    if (parts.getSize() >= 12) {
        o.setDiscountCode(StringHelper::trim(TextCodec::unescape(parts[11])));
    }

    // Cột 13–14 (chỉ số 12–13): vatRate|vatAmount (v3); cờ LEGACY/-1/rỗng hoặc bản ghi v1/v2 giữ vatApplied = false
    if (parts.getSize() >= 14) {
        const std::string rawVatRate = StringHelper::trim(parts[12]);
        const std::string rawVatAmt = StringHelper::trim(parts[13]);
        if (rawVatRate.empty() || rawVatRate == "LEGACY" || rawVatRate == "-1") {
            o.setVat(0.0, 0.0, false);
        } else {
            double parsedRate = 0.0;
            if (PricingCalculator::tryParseVatRate(rawVatRate, parsedRate)) {
                double parsedAmt = rawVatAmt.empty() ? 0.0 : StringHelper::parsePrice(rawVatAmt);
                o.setVat(parsedRate, parsedAmt, true);
            } else {
                o.setVat(0.0, 0.0, false);
            }
        }
    } else {
        o.setVat(0.0, 0.0, false);
    }

    // Phân tích danh sách chi tiết: phoneId,phoneName,quantity,unitPrice[,unitCost];...
    if (!StringHelper::trim(parts[10]).empty()) {
        Vector<std::string> detailTokens = TextCodec::splitFields(parts[10], ';');
        for (int i = 0; i < detailTokens.getSize(); ++i) {
            if (StringHelper::trim(detailTokens[i]).empty()) continue;
            Vector<std::string> d = TextCodec::splitFields(detailTokens[i], ',');
            if (d.getSize() >= 4) {
                try {
                    double parsedCost = -1.0;
                    if (d.getSize() >= 5) {
                        std::string rawCost = StringHelper::trim(d[4]);
                        if (!rawCost.empty() && rawCost != "-1") {
                            parsedCost = StringHelper::parsePrice(rawCost);
                        }
                    }
                    OrderDetail od(
                        StringHelper::trim(TextCodec::unescape(d[0])),
                        TextCodec::unescape(d[1]),
                        std::stoi(StringHelper::trim(d[2])),
                        StringHelper::parsePrice(d[3]),
                        parsedCost
                    );
                    o.addDetail(od);
                } catch (...) {
                    // Bỏ qua dòng chi tiết bị lỗi định dạng
                }
            }
        }
    }

    return o;
}

#endif // ORDER_H
