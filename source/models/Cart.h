// ĐỐI TƯỢNG GIỎ HÀNG
#ifndef CART_H
#define CART_H

#include <string>
#include "Phone.h"
#include "../core/Vector.h"

class CartItem {
private:
    Phone phone;       // Điện thoại được thêm vào giỏ
    int quantity;      // Số lượng sản phẩm trong mục giỏ hàng
    double unitPrice;  // Đơn giá được lưu tại thời điểm thêm sản phẩm

public:
    CartItem(); // Tạo mục giỏ hàng rỗng
    CartItem(const Phone& phone, int quantity); // Tạo mục giỏ hàng từ điện thoại và số lượng

    Phone getPhone() const; // Lấy thông tin điện thoại trong mục hàng
    void setPhone(const Phone& p); // Thay điện thoại của mục hàng

    int getQuantity() const; // Lấy số lượng sản phẩm
    void setQuantity(int q); // Cập nhật số lượng sản phẩm

    double getUnitPrice() const; // Lấy đơn giá sản phẩm
    void setUnitPrice(double price); // Cập nhật đơn giá sản phẩm

    double getSubtotal() const; // Tính thành tiền của mục hàng
    void increaseQuantity(int amount); // Tăng số lượng thêm amount sản phẩm
};

class Cart {
private:
    std::string customerId; // Mã khách hàng sở hữu giỏ hàng
    Vector<CartItem> items; // Danh sách các mục sản phẩm trong giỏ

public:
    Cart(std::string custId = ""); // Tạo giỏ hàng, có thể gắn với mã khách hàng

    std::string getCustomerId() const; // Lấy mã khách hàng sở hữu giỏ
    void setCustomerId(const std::string& id); // Gán mã khách hàng cho giỏ

    const Vector<CartItem>& getItems() const; // Truy cập chỉ đọc danh sách mục hàng
    Vector<CartItem>& getItems(); // Truy cập danh sách mục hàng để chỉnh sửa

    void addItem(const Phone& phone, int quantity); // Thêm điện thoại hoặc cộng dồn số lượng đã có
    bool removeItem(const std::string& phoneId); // Xóa sản phẩm theo mã, trả về false nếu không tìm thấy
    bool updateQuantity(const std::string& phoneId, int newQuantity); // Cập nhật số lượng hoặc xóa nếu số lượng không dương
    double calculateTotal() const; // Tính tổng tiền các mục trong giỏ
    int getTotalItemCount() const; // Tính tổng số sản phẩm, cộng số lượng từng mục
    void clear(); // Xóa toàn bộ sản phẩm khỏi giỏ
    bool isEmpty() const; // Kiểm tra giỏ có sản phẩm hay không
};

// ================= IMPLEMENTATION CARTITEM =================

// Hàm dựng mặc định
inline CartItem::CartItem() : phone(), quantity(0), unitPrice(0.0) {}

// Hàm dựng đủ tham số
inline CartItem::CartItem(const Phone& phone, int quantity)
    : phone(phone), quantity(quantity), unitPrice(phone.getSellingPrice()) {}

// Hàm có chức năng trả về Phone mà CardItem đang chứa
inline Phone CartItem::getPhone() const { return phone; }

// Hàm có chức năng gán Phone cho CardItem chứa
inline void CartItem::setPhone(const Phone& p) { phone = p; }

// Hàm getter / setter cho số lượng
inline int CartItem::getQuantity() const { return quantity; }
inline void CartItem::setQuantity(int q) { quantity = q; }

// Hàm setter / getter cho đơn giá điện thoại
inline double CartItem::getUnitPrice() const { return unitPrice; }
inline void CartItem::setUnitPrice(double price) { unitPrice = price; }

// Hàm có chức năng tính tổng số tiền của sản phầm hiện tại
inline double CartItem::getSubtotal() const {
    return unitPrice * quantity;
}

// Hàm có chức năng tăng số lượng sản phẩm hiện tại lên amount
inline void CartItem::increaseQuantity(int amount) {
    if (amount > 0) quantity += amount;
}

// ================= IMPLEMENTATION CART =================

// Hàm dựng có đủ đối số
inline Cart::Cart(std::string custId) : customerId(custId) {}

// Hàm setter / getter cho CustomerID
inline std::string Cart::getCustomerId() const { return customerId; }
inline void Cart::setCustomerId(const std::string& id) { customerId = id; }

// Hàm setter / getter cho từng item
inline const Vector<CartItem>& Cart::getItems() const { return items; }
inline Vector<CartItem>& Cart::getItems() { return items; }

// Hàm thêm sản phẩm mới vào giỏ hàng
inline void Cart::addItem(const Phone& phone, int quantity) {
    if (quantity <= 0) return;

    for (int i = 0; i < items.getSize(); ++i) {
        if (items[i].getPhone().getID() == phone.getID()) { // Cộng dồn vào nếu đã tồn tại
            items[i].increaseQuantity(quantity);
            return;
        }
    }
    items.push_back(CartItem(phone, quantity));
}

// Xóa sản phẩm trong giỏ hàng
inline bool Cart::removeItem(const std::string& phoneId) {
    for (int i = 0; i < items.getSize(); ++i) {
        if (items[i].getPhone().getID() == phoneId) { // Xóa nếu có tồn tại bên trong giỏ hàng
            return items.removeAt(i);
        }
    }
    return false;
}

// Cập nhật số lượng mới cho sản phẩm trong giỏ hàng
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

// Tính tổng giá trị của cả giỏ hàng
inline double Cart::calculateTotal() const {
    double total = 0.0;
    for (int i = 0; i < items.getSize(); ++i) {
        total += items[i].getSubtotal();
    }
    return total;
}

// Tính tổng số lượng sản phẩm có trong giỏ hàng
inline int Cart::getTotalItemCount() const {
    int count = 0;
    for (int i = 0; i < items.getSize(); ++i) {
        count += items[i].getQuantity();
    }
    return count;
}

// Hàm có chức năng dọn sạch giỏ hàng
inline void Cart::clear() {
    items.clear();
}

// Hàm trả về liệu giỏ hàng có rỗng không
inline bool Cart::isEmpty() const {
    return items.isEmpty();
}

#endif // CART_H
