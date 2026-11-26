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

class ShippingInfo {
private:
    std::string receiverName; // Tên người nhận hàng
    std::string phoneNumber;  // Số điện thoại liên hệ của người nhận
    std::string address;      // Địa chỉ giao hàng

public:
    ShippingInfo(); // Tạo thông tin giao hàng rỗng
    ShippingInfo(std::string name, std::string phone, std::string addr); // Tạo thông tin người nhận và địa chỉ giao hàng

    std::string getReceiverName() const; // Lấy tên người nhận
    std::string getPhoneNumber() const; // Lấy số điện thoại người nhận
    std::string getAddress() const; // Lấy địa chỉ giao hàng

    void setReceiverName(const std::string& name); // Cập nhật tên người nhận
    void setPhoneNumber(const std::string& phone); // Cập nhật số điện thoại người nhận
    void setAddress(const std::string& addr); // Cập nhật địa chỉ giao hàng
};

class OrderDetail {
private:
    std::string phoneId;   // Mã điện thoại trong đơn hàng
    std::string phoneName; // Tên điện thoại được lưu tại thời điểm đặt hàng
    int quantity;          // Số lượng điện thoại đặt mua
    double unitPrice;      // Đơn giá bán tại thời điểm đặt hàng
    double unitCost; // Giá vốn snapshot tại thời điểm bán (-1 nếu chưa ghi nhận ở bản ghi cũ)

public:
    OrderDetail(); // Tạo chi tiết đơn hàng rỗng
    OrderDetail(std::string id, std::string name, int qty, double price, double cost = -1.0); // Tạo chi tiết từ sản phẩm, số lượng, giá bán và giá vốn

    std::string getPhoneId() const; // Lấy mã điện thoại
    std::string getPhoneName() const; // Lấy tên điện thoại đã lưu
    int getQuantity() const; // Lấy số lượng đặt mua
    double getUnitPrice() const; // Lấy đơn giá bán
    double getUnitCost() const; // Lấy giá vốn đã lưu, -1 nếu dữ liệu cũ chưa có
    bool hasUnitCost() const; // Kiểm tra chi tiết đã có giá vốn hợp lệ

    void setQuantity(int q); // Cập nhật số lượng
    void setUnitPrice(double p); // Cập nhật đơn giá bán
    void setUnitCost(double c); // Cập nhật giá vốn

    double getSubtotal() const; // Tính thành tiền bán của chi tiết
    double getTotalCost() const; // Tính tổng giá vốn của chi tiết
};

class Order {
private:
    std::string id;                  // Mã đơn hàng
    std::string customerId;          // Mã khách hàng đặt hàng
    DeliveryMethod deliveryMethod;   // Hình thức nhận hàng
    PaymentMethod paymentMethod;     // Phương thức thanh toán
    Vector<OrderDetail> details;     // Danh sách sản phẩm và số lượng đặt
    ShippingInfo shippingInfo;       // Thông tin người nhận và giao hàng
    OrderStatus status;              // Trạng thái xử lý đơn hàng
    DateTime orderTime;              // Thời điểm tạo đơn hàng
    double discountAmount;           // Số tiền giảm giá áp dụng
    std::string discountCode;        // Mã giảm giá được sử dụng
    double vatRate;                  // Thuế suất VAT
    double vatAmount;                // Tiền VAT được tính
    bool vatApplied;                 // Cho biết đơn hàng có ghi nhận VAT hay thuộc dữ liệu cũ

public:
    Order(); // Tạo đơn hàng mặc định đang chờ xử lý
    Order(std::string id, std::string customerId, DeliveryMethod deliv, 
          PaymentMethod pay, ShippingInfo ship, std::string discCode = ""); // Tạo đơn hàng với hình thức giao và thanh toán

    std::string getID() const; // Lấy mã đơn hàng
    std::string getCustomerId() const; // Lấy mã khách hàng đặt hàng
    DeliveryMethod getDeliveryMethod() const; // Lấy hình thức nhận hàng
    PaymentMethod getPaymentMethod() const; // Lấy phương thức thanh toán
    const Vector<OrderDetail>& getDetails() const; // Lấy danh sách chi tiết chỉ đọc
    Vector<OrderDetail>& getDetails(); // Lấy danh sách chi tiết để chỉnh sửa
    ShippingInfo getShippingInfo() const; // Lấy thông tin giao hàng
    OrderStatus getStatus() const; // Lấy trạng thái hiện tại của đơn
    DateTime getOrderTime() const; // Lấy thời điểm đặt hàng
    double getDiscountAmount() const; // Lấy số tiền giảm giá
    std::string getDiscountCode() const; // Lấy mã giảm giá đã áp dụng
    double getVatRate() const; // Lấy thuế suất VAT
    double getVatAmount() const; // Lấy số tiền VAT
    bool isVatApplied() const; // Kiểm tra đơn hàng có áp dụng VAT
    bool isLegacyNoVat() const; // Kiểm tra đơn hàng thuộc dữ liệu cũ không lưu VAT

    void setID(const std::string& orderId); // Cập nhật mã đơn hàng
    void setCustomerId(const std::string& custId); // Gán khách hàng đặt đơn
    void setStatus(OrderStatus s); // Cập nhật trạng thái xử lý đơn
    void setDiscountAmount(double d); // Cập nhật số tiền giảm giá
    void setDiscountCode(const std::string& code); // Gán mã giảm giá
    void setOrderTime(const DateTime& dt); // Cập nhật thời điểm đặt hàng
    void setVat(double rate, double amount, bool applied = true); // Gán thuế suất, tiền VAT và trạng thái áp dụng
    void setDeliveryMethod(DeliveryMethod m); // Cập nhật hình thức nhận hàng
    void setPaymentMethod(PaymentMethod p); // Cập nhật phương thức thanh toán
    void setShippingInfo(const ShippingInfo& s); // Cập nhật thông tin giao hàng

    void addDetail(const OrderDetail& detail); // Thêm sản phẩm vào đơn hàng
    double calculateSubtotal() const; // Tính tổng tiền hàng trước giảm giá và VAT
    double calculateNetRevenue() const; // Tính doanh thu sau giảm giá, chưa gồm VAT
    double calculateTotal() const; // Tính tổng tiền khách cần thanh toán
    PricingBreakdown getPricingBreakdown() const; // Lấy bảng phân rã tiền hàng, giảm giá và VAT
    void confirm(); // Chuyển đơn hàng sang trạng thái đã xác nhận
    void cancel(); // Hủy đơn hàng

    // Format v3: id|customerId|deliveryMethod|paymentMethod|status|orderTime|discountAmount|receiverName|phone|address|details|discountCode|vatRate|vatAmount
    std::string toFileString() const; // Chuyển đơn hàng thành dòng dữ liệu lưu tệp
    static Order fromFileLine(const std::string& line); // Phân tích một dòng dữ liệu thành đơn hàng
};

// ================= IMPLEMENTATION SHIPPINGINFO =================

inline ShippingInfo::ShippingInfo() : receiverName(""), phoneNumber(""), address("") {}

inline ShippingInfo::ShippingInfo(std::string name, std::string phone, std::string addr)
    : receiverName(name), phoneNumber(phone), address(addr) {}

inline std::string ShippingInfo::getReceiverName() const { return receiverName; }
inline std::string ShippingInfo::getPhoneNumber() const { return phoneNumber; }
inline std::string ShippingInfo::getAddress() const { return address; }

inline void ShippingInfo::setReceiverName(const std::string& name) { receiverName = name; }
inline void ShippingInfo::setPhoneNumber(const std::string& phone) { phoneNumber = phone; }
inline void ShippingInfo::setAddress(const std::string& addr) { address = addr; }

// ================= IMPLEMENTATION ORDERDETAIL =================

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

// ================= IMPLEMENTATION ORDER =================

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

// Format v3: id|customerId|deliveryMethod|paymentMethod|status|orderTime|discountAmount|receiverName|phone|address|details|discountCode|vatRate|vatAmount
// details: phoneId,phoneName,quantity,unitPrice,unitCost;...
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

// Phân tích dòng dữ liệu từ Orders.txt thành đối tượng Order (tương thích ngược v1/v2/v3)
inline Order Order::fromFileLine(const std::string& line) {
    Vector<std::string> parts = TextCodec::splitFields(line, '|');
    if (parts.getSize() < 11) return Order(); // Dòng không hợp lệ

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

    // Cột 12 (index 11): discountCode nếu có
    if (parts.getSize() >= 12) {
        o.setDiscountCode(StringHelper::trim(TextCodec::unescape(parts[11])));
    }

    // Cột 13-14 (index 12-13): vatRate|vatAmount (v3). Bản ghi cũ giữ nguyên vatApplied = false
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

    // Parse details: phoneId,phoneName,quantity,unitPrice[,unitCost];...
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
                    // Bỏ qua chi tiết lỗi
                }
            }
        }
    }

    return o;
}

#endif // ORDER_H
