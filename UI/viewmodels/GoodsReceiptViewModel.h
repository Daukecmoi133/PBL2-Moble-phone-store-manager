#ifndef GOODS_RECEIPT_VIEWMODEL_H
#define GOODS_RECEIPT_VIEWMODEL_H

#include <string>
#include "../../source/core/Vector.h"

// Chi tiết mặt hàng trong phiếu nhập kho
struct GoodsReceiptDetailViewModel {
    std::string phoneId;
    std::string phoneName;
    int quantity;
    double importPrice;
    double subtotal;

    GoodsReceiptDetailViewModel() : quantity(0), importPrice(0.0), subtotal(0.0) {}
};

// ViewModel hiển thị một phiếu nhập kho
struct GoodsReceiptSummaryViewModel {
    std::string id;
    std::string supplierId;
    std::string supplierName;
    std::string employeeId;
    std::string employeeName;
    std::string importTime;
    double totalAmount;
    Vector<GoodsReceiptDetailViewModel> details;

    GoodsReceiptSummaryViewModel() : totalAmount(0.0) {}
};

// Form tạo phiếu nhập kho
struct CreateReceiptRequest {
    std::string supplierId;
    std::string employeeId;
    Vector<GoodsReceiptDetailViewModel> items;
};

#endif // GOODS_RECEIPT_VIEWMODEL_H
