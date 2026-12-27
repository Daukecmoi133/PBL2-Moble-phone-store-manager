// ============================================================================
// CHECK / REFERENCE CHECKER - Kiểm tra định dạng mã và toàn vẹn tham chiếu
// ----------------------------------------------------------------------------
// Vai trò:
// - Cung cấp hàm chuẩn hóa kiểm tra định dạng mã định danh (ID) theo tiền tố.
// - Cung cấp lớp ReferenceChecker bảo vệ toàn vẹn tham chiếu giữa các bảng dữ liệu.
// Cấu trúc dữ liệu tự cài đặt sử dụng:
// - Vector: duyệt danh sách đơn hàng, hóa đơn, phiếu nhập và yêu cầu bảo hành.
// Ràng buộc nghiệp vụ cốt lõi:
// - Ngăn chặn xóa Sản phẩm, Khách hàng, Nhân viên, Nhà cung cấp hoặc Mã giảm giá
//   nếu thực thể đó đã được tham chiếu trong chứng từ/giao dịch lịch sử.
// ============================================================================
#ifndef CHECK_H
#define CHECK_H

#include <iostream>
#include <string>
#include <cctype>
#include "../repositories/OrderRepository.h"
#include "../repositories/InvoiceRepository.h"
#include "../repositories/StockReceiptRepository.h"
#include "../repositories/WarrantyRequestRepository.h"
#include "../utils/IdGenerator.h"


// Kiểm tra định dạng mã định danh theo quy ước PREFIX-000001 hoặc PREFIX-ddmmyyyy-000001
inline bool isValidID(const std::string& id, const std::string& prefix,
                      std::string& errorMessage, bool includesDate = false) {
    if (!IdGenerator::isValidId(id, prefix, includesDate)) {
        errorMessage = "Mã ID phải đúng định dạng " + prefix +
                       (includesDate ? "-ddmmyyyy-000001." : "-000001.");
        return false;
    }
    return true;
}

// ReferenceChecker: Kiểm tra ràng buộc toàn vẹn tham chiếu (Reference Integrity)
// Chống xóa dữ liệu danh mục khi đã phát sinh giao dịch ở các Repository liên quan
class ReferenceChecker {
private:
    OrderRepository* orderRepo;
    InvoiceRepository* invoiceRepo;
    StockReceiptRepository* stockReceiptRepo;
    WarrantyRequestRepository* warrantyRequestRepo;

public:
    // Khởi tạo với con trỏ tới các Repository giao dịch cần kiểm tra ràng buộc
    ReferenceChecker(
        OrderRepository* oRepo = nullptr,
        InvoiceRepository* iRepo = nullptr,
        StockReceiptRepository* sRepo = nullptr,
        WarrantyRequestRepository* wRepo = nullptr
    ) : orderRepo(oRepo),
        invoiceRepo(iRepo),
        stockReceiptRepo(sRepo),
        warrantyRequestRepo(wRepo) {}

    // Tiêm/gắn các Repository giao dịch sau khi khởi tạo
    void setOrderRepo(OrderRepository* repo) { orderRepo = repo; }
    void setInvoiceRepo(InvoiceRepository* repo) { invoiceRepo = repo; }
    void setStockReceiptRepo(StockReceiptRepository* repo) { stockReceiptRepo = repo; }
    void setWarrantyRequestRepo(WarrantyRequestRepository* repo) { warrantyRequestRepo = repo; }

    // Kiểm tra sản phẩm đã xuất hiện trong Đơn hàng, Hóa đơn, Phiếu nhập hoặc Yêu cầu bảo hành chưa
    bool isPhoneReferenced(const std::string& phoneID) const {
        if (orderRepo != nullptr && orderRepo->containsPhone(phoneID)) {
            return true;
        }
        if (invoiceRepo != nullptr && invoiceRepo->containsPhone(phoneID)) {
            return true;
        }
        if (stockReceiptRepo != nullptr && stockReceiptRepo->containsPhone(phoneID)) {
            return true;
        }
        if (warrantyRequestRepo != nullptr) {
            const Vector<WarrantyRequest>& requests = warrantyRequestRepo->getAll();
            for (int i = 0; i < requests.getSize(); ++i) {
                if (requests[i].getPhoneId() == phoneID) {
                    return true;
                }
            }
        }
        return false;
    }

    // Kiểm tra khách hàng đã phát sinh Đơn hàng, Hóa đơn hoặc Yêu cầu bảo hành chưa
    bool isCustomerReferenced(const std::string& customerId) const {
        if (orderRepo != nullptr) {
            const Vector<Order>& orders = orderRepo->getAllOrders();
            for (int i = 0; i < orders.getSize(); ++i) {
                if (orders[i].getCustomerId() == customerId) {
                    return true;
                }
            }
        }
        if (invoiceRepo != nullptr) {
            const Vector<Invoice>& invoices = invoiceRepo->getAll();
            for (int i = 0; i < invoices.getSize(); ++i) {
                if (invoices[i].getCustomerId() == customerId) {
                    return true;
                }
            }
        }
        if (warrantyRequestRepo != nullptr) {
            const Vector<WarrantyRequest>& requests = warrantyRequestRepo->getAll();
            for (int i = 0; i < requests.getSize(); ++i) {
                if (requests[i].getCustomerId() == customerId) {
                    return true;
                }
            }
        }
        return false;
    }

    // Kiểm tra nhân viên đã lập Hóa đơn hoặc Phiếu nhập kho nào chưa
    bool isEmployeeReferenced(const std::string& employeeId) const {
        if (invoiceRepo != nullptr) {
            const Vector<Invoice>& invoices = invoiceRepo->getAll();
            for (int i = 0; i < invoices.getSize(); ++i) {
                if (invoices[i].getEmployeeId() == employeeId) {
                    return true;
                }
            }
        }
        if (stockReceiptRepo != nullptr) {
            const Vector<ImportReceipt>& receipts = stockReceiptRepo->getAll();
            for (int i = 0; i < receipts.getSize(); ++i) {
                if (receipts[i].getEmployeeId() == employeeId) {
                    return true;
                }
            }
        }
        return false;
    }

    // Kiểm tra nhà cung cấp đã gắn với Phiếu nhập kho nào chưa
    bool isSupplierReferenced(const std::string& supplierId) const {
        if (stockReceiptRepo != nullptr) {
            const Vector<ImportReceipt>& receipts = stockReceiptRepo->getAll();
            for (int i = 0; i < receipts.getSize(); ++i) {
                if (receipts[i].getSupplierId() == supplierId) {
                    return true;
                }
            }
        }
        return false;
    }

    // Kiểm tra mã giảm giá đã được áp dụng trong Đơn hàng hoặc Hóa đơn nào chưa
    bool isDiscountReferenced(const std::string& code) const {
        if (code.empty()) {
            return false;
        }
        if (orderRepo != nullptr) {
            const Vector<Order>& orders = orderRepo->getAllOrders();
            for (int i = 0; i < orders.getSize(); ++i) {
                if (orders[i].getDiscountCode() == code) {
                    return true;
                }
            }
        }
        if (invoiceRepo != nullptr) {
            const Vector<Invoice>& invoices = invoiceRepo->getAll();
            for (int i = 0; i < invoices.getSize(); ++i) {
                if (invoices[i].getDiscountCode() == code) {
                    return true;
                }
            }
        }
        return false;
    }
};

#endif // CHECK_H