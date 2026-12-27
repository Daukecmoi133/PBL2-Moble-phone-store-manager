/*
 * Tệp: Cart.h
 * Vai trò OOP: Mô hình Giỏ hàng tạm trong phiên mua sắm gồm hai lớp:
 *              - `CartItem`: hợp thành với `Phone`, lưu bản chụp đơn giá (`unitPrice`)
 *                tại thời điểm thêm vào giỏ và tính thành tiền từng dòng hàng.
 *              - `Cart`: hợp thành danh sách `Vector<CartItem>` gắn với `customerId`,
 *                cung cấp các thao tác thêm/cập nhật/xóa mục hàng và tính tổng tiền giỏ.
 * Lưu trữ: Dữ liệu phiên tạm trong bộ nhớ (in-memory), không lưu trực tiếp ra tệp `.txt`.
 */
#ifndef CART_H
#define CART_H

#include <string>
#include "Phone.h"
#include "../core/Vector.h"

// Một dòng sản phẩm trong giỏ hàng (hợp thành với Phone)
class CartItem {
private:
    Phone phone;       // Đối tượng điện thoại được thêm vào giỏ
    int quantity;      // Số lượng sản phẩm trong dòng giỏ hàng
    double unitPrice;  // Đơn giá chụp tại thời điểm thêm sản phẩm vào giỏ

public:
    CartItem(); // Hàm dựng mặc định tạo mục giỏ hàng rỗng
    CartItem(const Phone& phone, int quantity); // Hàm dựng khởi tạo mục hàng từ Phone và số lượng

    Phone getPhone() const;        // Lấy thông tin điện thoại trong mục hàng
    void setPhone(const Phone& p); // Cập nhật đối tượng điện thoại trong mục hàng

    int getQuantity() const;       // Lấy số lượng sản phẩm
    void setQuantity(int q);       // Cập nhật số lượng sản phẩm

    double getUnitPrice() const;       // Lấy đơn giá đã lưu
    void setUnitPrice(double price);   // Cập nhật đơn giá

    double getSubtotal() const;        // Tính thành tiền của mục hàng (unitPrice * quantity)
    void increaseQuantity(int amount); // Cộng thêm số lượng dương vào mục hàng hiện tại
};

// Giỏ hàng mua sắm của khách hàng (hợp thành danh sách CartItem)
class Cart {
private:
    std::string customerId; // Mã khách hàng sở hữu giỏ hàng
    Vector<CartItem> items; // Danh sách các mục sản phẩm trong giỏ

public:
    Cart(std::string custId = ""); // Hàm dựng khởi tạo giỏ hàng, có thể gắn mã khách hàng

    std::string getCustomerId() const;         // Lấy mã khách hàng sở hữu giỏ
    void setCustomerId(const std::string& id); // Gán mã khách hàng sở hữu giỏ

    const Vector<CartItem>& getItems() const;  // Truy xuất chỉ đọc danh sách mục hàng
    Vector<CartItem>& getItems();              // Truy xuất danh sách mục hàng để chỉnh sửa

    void addItem(const Phone& phone, int quantity);                   // Thêm sản phẩm mới hoặc cộng dồn số lượng nếu đã có
    bool removeItem(const std::string& phoneId);                      // Xóa sản phẩm theo mã; trả về false nếu không tìm thấy
    bool updateQuantity(const std::string& phoneId, int newQuantity); // Cập nhật số lượng mới hoặc tự xóa nếu newQuantity <= 0
    double calculateTotal() const;                                    // Tính tổng thành tiền toàn bộ giỏ hàng
    int getTotalItemCount() const;                                    // Tính tổng số lượng sản phẩm trong giỏ
    void clear();                                                     // Xóa sạch toàn bộ mục hàng trong giỏ
    bool isEmpty() const;                                             // Kiểm tra giỏ hàng có đang rỗng hay không
};

// ================= CÀI ĐẶT LỚP CARTITEM =================

inline CartItem::CartItem() : phone(), quantity(0), unitPrice(0.0) {}

inline CartItem::CartItem(const Phone& phone, int quantity)
    : phone(phone), quantity(quantity), unitPrice(phone.getSellingPrice()) {}

inline Phone CartItem::getPhone() const { return phone; }
inline void CartItem::setPhone(const Phone& p) { phone = p; }

inline int CartItem::getQuantity() const { return quantity; }
inline void CartItem::setQuantity(int q) { quantity = q; }

inline double CartItem::getUnitPrice() const { return unitPrice; }
inline void CartItem::setUnitPrice(double price) { unitPrice = price; }

// Thành tiền của một dòng hàng trong giỏ
inline double CartItem::getSubtotal() const {
    return unitPrice * quantity;
}

// Chỉ cộng dồn khi số lượng tăng thêm dương
inline void CartItem::increaseQuantity(int amount) {
    if (amount > 0) quantity += amount;
}

// ================= CÀI ĐẶT LỚP CART =================

inline Cart::Cart(std::string custId) : customerId(custId) {}

inline std::string Cart::getCustomerId() const { return customerId; }
inline void Cart::setCustomerId(const std::string& id) { customerId = id; }

inline const Vector<CartItem>& Cart::getItems() const { return items; }
inline Vector<CartItem>& Cart::getItems() { return items; }

// Thêm sản phẩm vào giỏ: cộng dồn nếu trùng mã sản phẩm, ngược lại chèn CartItem mới
inline void Cart::addItem(const Phone& phone, int quantity) {
    if (quantity <= 0) return;

    for (int i = 0; i < items.getSize(); ++i) {
        if (items[i].getPhone().getID() == phone.getID()) { // Cộng dồn nếu sản phẩm đã có trong giỏ
            items[i].increaseQuantity(quantity);
            return;
        }
    }
    items.push_back(CartItem(phone, quantity));
}

// Xóa mục hàng khớp mã điện thoại khỏi giỏ
inline bool Cart::removeItem(const std::string& phoneId) {
    for (int i = 0; i < items.getSize(); ++i) {
        if (items[i].getPhone().getID() == phoneId) {
            return items.removeAt(i);
        }
    }
    return false;
}

// Cập nhật số lượng sản phẩm; tự động gọi removeItem nếu số lượng mới không dương
inline bool Cart::updateQuantity(const std::string& phoneId, int newQuantity) {
    if (newQuantity <= 0) {
        return removeItem(phoneId);
    }
    for (int i = 0; i < items.getSize(); ++i) {
        if (items[i].getPhone().getID() == phoneId) {
            items[i].setQuantity(newQuantity);
            return true;
        }
    }
    return false;
}

// Tính tổng giá trị của tất cả mục hàng trong giỏ
inline double Cart::calculateTotal() const {
    double total = 0.0;
    for (int i = 0; i < items.getSize(); ++i) {
        total += items[i].getSubtotal();
    }
    return total;
}

// Cộng dồn tổng số đơn vị sản phẩm đang có trong giỏ
inline int Cart::getTotalItemCount() const {
    int count = 0;
    for (int i = 0; i < items.getSize(); ++i) {
        count += items[i].getQuantity();
    }
    return count;
}

inline void Cart::clear() {
    items.clear();
}

inline bool Cart::isEmpty() const {
    return items.isEmpty();
}

#endif // CART_H
