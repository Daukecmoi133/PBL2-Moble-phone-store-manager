/*
 * Tệp: Common.h
 * Vai trò OOP: Định nghĩa các kiểu dữ liệu giá trị dùng chung (Value Object `Name`
 *              được hợp thành trong lớp cơ sở `People`), tập hợp các `enum class`
 *              nghiệp vụ cốt lõi (vai trò, phân quyền, trạng thái đơn hàng, giao nhận,
 *              thanh toán, khuyến mãi, bảo hành) và các hàm chuyển đổi hiển thị tiếng Việt.
 * Lưu trữ: Không lưu trực tiếp thành tệp riêng; các mã enum được tuần tự hóa dưới dạng
 *          số nguyên trong các tệp dữ liệu `.txt` của thực thể tương ứng.
 */
#ifndef COMMON_H
#define COMMON_H

#include <string>

// Kiểu dữ liệu giá trị đại diện cho họ tên con người (hợp thành trong People)
struct Name {
    std::string firstName;  // Tên (hoặc phần tên thứ nhất theo quy ước lưu trữ)
    std::string middleName; // Tên đệm
    std::string lastName;   // Họ (hoặc chuỗi họ tên đầy đủ với người liên hệ nhà cung cấp)

    Name(); // Hàm dựng mặc định tạo tên rỗng
    Name(std::string first, std::string middle, std::string last); // Hàm dựng khởi tạo đầy đủ 3 thành phần tên

    std::string getFullName() const; // Ghép các thành phần không rỗng thành chuỗi họ tên đầy đủ
};

// ================= CÀI ĐẶT STRUCT NAME =================

inline Name::Name() : firstName(""), middleName(""), lastName("") {}

inline Name::Name(std::string first, std::string middle, std::string last)
    : firstName(first), middleName(middle), lastName(last) {}

// Ghép các phần tên không rỗng, tự động chèn khoảng trắng giữa các thành phần
inline std::string Name::getFullName() const {
    std::string full = "";
    if (!firstName.empty()) full += firstName;
    if (!middleName.empty()) {
        if (!full.empty()) full += " ";
        full += middleName;
    }
    if (!lastName.empty()) {
        if (!full.empty()) full += " ";
        full += lastName;
    }
    return full;
}

// ================= CÁC ENUM NGHIỆP VỤ & HÀM CHUYỂN ĐỔI =================

// Vai trò người dùng trong hệ thống phân quyền (RBAC)
enum class RoleType {
    ADMIN,              // Quản trị viên hệ thống
    SALE_EMPLOYEE,      // Nhân viên bán hàng
    WAREHOUSE_EMPLOYEE, // Nhân viên quản lý kho
    CUSTOMER            // Khách hàng
};

// Chuyển đổi mã vai trò sang tên hiển thị tiếng Việt
inline std::string roleTypeToString(RoleType role) {
    switch (role) {
        case RoleType::ADMIN: return "Quản trị viên (Admin)";
        case RoleType::SALE_EMPLOYEE: return "Nhân viên Bán hàng";
        case RoleType::WAREHOUSE_EMPLOYEE: return "Nhân viên Kho";
        case RoleType::CUSTOMER: return "Khách hàng";
        default: return "Chưa xác định";
    }
}

// Danh mục quyền hạn chi tiết gán cho từng vai trò (Role)
enum class Permission {
    PRODUCT_VIEW,   // Xem danh mục sản phẩm
    PRODUCT_CREATE, // Thêm sản phẩm mới
    PRODUCT_UPDATE, // Cập nhật thông tin sản phẩm
    PRODUCT_DELETE, // Xóa sản phẩm

    ORDER_VIEW,   // Xem đơn hàng
    ORDER_CREATE, // Tạo đơn hàng mới

    INVOICE_CREATE, // Lập hóa đơn thanh toán

    STOCK_VIEW,   // Xem tồn kho
    STOCK_UPDATE, // Nhập / điều chỉnh tồn kho

    EMPLOYEE_VIEW,   // Xem danh sách nhân viên
    EMPLOYEE_CREATE  // Thêm nhân viên mới
};

// Vòng đời trạng thái của đơn hàng
enum class OrderStatus {
    PENDING,        // Đang chờ xử lý
    CONFIRMED,      // Đã xác nhận
    PREPARING,      // Đang chuẩn bị / đóng gói hàng
    READY_FOR_PICKUP, // Sẵn sàng nhận tại cửa hàng
    SHIPPING,       // Đang giao hàng
    COMPLETED,      // Đã hoàn tất
    CANCELLED       // Đã hủy
};

// Chuyển đổi trạng thái đơn hàng sang chuỗi tiếng Việt
inline std::string orderStatusToString(OrderStatus status) {
    switch (status) {
        case OrderStatus::PENDING: return "Chờ xử lý";
        case OrderStatus::CONFIRMED: return "Đã xác nhận";
        case OrderStatus::PREPARING: return "Đang đóng gói";
        case OrderStatus::READY_FOR_PICKUP: return "Sẵn sàng nhận hàng";
        case OrderStatus::SHIPPING: return "Đang giao hàng";
        case OrderStatus::COMPLETED: return "Hoàn thành";
        case OrderStatus::CANCELLED: return "Đã hủy";
        default: return "Không rõ";
    }
}

// Hình thức nhận hàng của đơn hàng
enum class DeliveryMethod {
    PICKUP,         // Nhận trực tiếp tại cửa hàng
    DELIVERY        // Giao hàng tận nơi
};

// Chuyển đổi hình thức nhận hàng sang chuỗi tiếng Việt
inline std::string deliveryMethodToString(DeliveryMethod method) {
    switch (method) {
        case DeliveryMethod::PICKUP: return "Nhận tại cửa hàng";
        case DeliveryMethod::DELIVERY: return "Giao tận nơi";
        default: return "Không rõ";
    }
}

// Phương thức thanh toán cho đơn hàng và hóa đơn
enum class PaymentMethod {
    CASH,           // Tiền mặt
    BANK_TRANSFER,  // Chuyển khoản ngân hàng
    CREDIT_CARD     // Thẻ tín dụng
};

// Chuyển đổi phương thức thanh toán sang chuỗi tiếng Việt
inline std::string paymentMethodToString(PaymentMethod method) {
    switch (method) {
        case PaymentMethod::CASH: return "Tiền mặt";
        case PaymentMethod::BANK_TRANSFER: return "Chuyển khoản";
        case PaymentMethod::CREDIT_CARD: return "Thẻ tín dụng";
        default: return "Không rõ";
    }
}

// Loại chiết khấu của mã giảm giá (DiscountCode)
enum class DiscountType {
    PERCENTAGE,     // Giảm theo tỷ lệ phần trăm (%)
    FIXED_AMOUNT    // Giảm theo số tiền cố định (VNĐ)
};

// Trạng thái hiệu lực của hồ sơ / chính sách bảo hành (Warranty)
enum class WarrantyPolicyStatus {
    ACTIVE,         // Đang còn hiệu lực
    EXPIRED,        // Đã hết hạn bảo hành
    VOIDED          // Bị vô hiệu hóa / từ chối bảo hành
};

// Chuyển đổi trạng thái hồ sơ bảo hành sang chuỗi tiếng Việt
inline std::string warrantyPolicyStatusToString(WarrantyPolicyStatus status) {
    switch (status) {
        case WarrantyPolicyStatus::ACTIVE: return "Đang hiệu lực";
        case WarrantyPolicyStatus::EXPIRED: return "Hết hạn";
        case WarrantyPolicyStatus::VOIDED: return "Vô hiệu hóa";
        default: return "Không rõ";
    }
}

// Trạng thái xử lý phiếu yêu cầu bảo hành (WarrantyRequest) — thứ tự mã tệp 0..3
enum class WarrantyStatus {
    RECEIVED,       // 0: Mới tiếp nhận
    PROCESSING,     // 1: Đang xử lý
    RESOLVED,       // 2: Đã hoàn tất
    REJECTED        // 3: Từ chối bảo hành
};

// Chuyển đổi trạng thái yêu cầu bảo hành sang chuỗi tiếng Việt
inline std::string warrantyStatusToString(WarrantyStatus status) {
    switch (status) {
        case WarrantyStatus::RECEIVED: return "Mới tiếp nhận";
        case WarrantyStatus::PROCESSING: return "Đang xử lý";
        case WarrantyStatus::RESOLVED: return "Đã hoàn tất";
        case WarrantyStatus::REJECTED: return "Từ chối bảo hành";
        default: return "Chưa rõ";
    }
}

// Bí danh tương thích ngược cho tên kiểu cũ WarrantyRequestStatus
using WarrantyRequestStatus = WarrantyStatus;
inline std::string warrantyRequestStatusToString(WarrantyRequestStatus status) {
    return warrantyStatusToString(status);
}

#endif // COMMON_H
