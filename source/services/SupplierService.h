// ============================================================================
// SUPPLIER SERVICE - Tầng nghiệp vụ quản lý nhà cung cấp và nhập kho
// ----------------------------------------------------------------------------
// Vai trò:
// - Quản lý danh mục nhà cung cấp (CRUD), xác thực danh mục sản phẩm thuộc nhà
//   cung cấp và thực thi quy trình nhập kho (tạo phiếu nhập + cộng tồn kho +
//   đồng bộ giá vốn nhập mới nhất).
// Cấu trúc dữ liệu tự cài đặt sử dụng:
// - Vector: lưu trữ và duyệt danh sách nhà cung cấp, phiếu nhập, chi tiết nhập
//   và sản phẩm thuộc phạm vi cung cấp.
// Ràng buộc nghiệp vụ cốt lõi:
// - Chặn xóa nhà cung cấp đang được tham chiếu bởi phiếu nhập kho.
// - Xác thực quan hệ Nhà cung cấp – Sản phẩm chỉ dựa trên danh mục xác nhận
//   (Device/SupplierProducts.txt) hoặc lịch sử phiếu nhập thực tế, không dựa
//   trên suy đoán theo tên thương hiệu.
// - Giao dịch đa tệp nguyên tử FileTransaction giữa StockReceipts.txt và
//   Products.txt: kiểm tra toàn bộ dòng chi tiết trước khi ghi, lưu phiếu nhập,
//   cộng tồn kho kèm giá vốn mới qua PhoneService::receiveStockWithCost và tự
//   động hoàn nguyên cả tệp lẫn RAM nếu bất kỳ bước nào thất bại.
// ============================================================================
#ifndef SUPPLIERSERVICE_H
#define SUPPLIERSERVICE_H

#include <iostream>
#include <string>
#include <fstream>
#include "../models/Supplier.h"
#include "../models/ImportReceipt.h"
#include "../core/Vector.h"
#include "../repositories/SupplierRepository.h"
#include "../repositories/StockReceiptRepository.h"
#include "../utils/StringHelper.h"
#include "../utils/PathHelper.h"
#include "../utils/SchemaHelper.h"
#include "../utils/TextCodec.h"
#include "Check.h"
#include "PhoneService.h"
#include "../utils/TransactionCoordinator.h"

// Tầng Service: Quản lý nhà cung cấp, quan hệ cung ứng và giao dịch nhập kho nguyên tử
class SupplierService {
private:
    SupplierRepository& supplierRepo;
    StockReceiptRepository& receiptRepo;
    PhoneService* phoneService;   // Phối hợp cập nhật tồn kho và giá vốn nhập mới nhất

    // Kiểm tra hợp lệ thông tin nhà cung cấp (định dạng mã SUP, tên công ty, số điện thoại)
    bool validateSupplier(const Supplier& sup, std::string& errorMessage) const;

public:
    SupplierService(SupplierRepository& sRepo,
                    StockReceiptRepository& rRepo,
                    PhoneService* pService = nullptr);

    void setPhoneService(PhoneService* ps) { phoneService = ps; }

    SupplierRepository& getSupplierRepository() { return supplierRepo; }
    const SupplierRepository& getSupplierRepository() const { return supplierRepo; }
    StockReceiptRepository& getReceiptRepository() { return receiptRepo; }
    const StockReceiptRepository& getReceiptRepository() const { return receiptRepo; }
    // Nạp lại dữ liệu nhà cung cấp và phiếu nhập kho từ tệp
    void reload() { supplierRepo.loadFromFile(); receiptRepo.loadFromFile(); }

    // ==== QUẢN LÝ NHÀ CUNG CẤP (CRUD) ====
    const Vector<Supplier>& getAllSuppliers() const;
    Supplier* getSupplierById(const std::string& id);
    Vector<Supplier> searchByName(const std::string& keyword) const;

    bool addSupplier(const Supplier& sup, std::string& errorMessage);
    bool addSupplier(const Supplier& sup);
    bool updateSupplier(const Supplier& updated, std::string& errorMessage);
    bool updateSupplier(const Supplier& updated);
    // Xóa nhà cung cấp: chặn xóa nếu đang được tham chiếu bởi phiếu nhập kho
    bool deleteSupplier(const std::string& id, std::string& errorMessage);
    bool deleteSupplier(const std::string& id);

    // ==== TRA CỨU PHIẾU NHẬP KHO ====
    const Vector<ImportReceipt>& getAllReceipts() const;
    ImportReceipt* getReceiptById(const std::string& id);
    Vector<ImportReceipt> getReceiptsBySupplierId(const std::string& supplierId) const;

    // ==== QUAN HỆ NHÀ CUNG CẤP – SẢN PHẨM ====
    // Xác thực sản phẩm thuộc danh mục cung cấp (SupplierProducts.txt hoặc lịch sử nhập)
    bool isProductSuppliedBy(const std::string& supplierId, const std::string& phoneId) const;
    // Liệt kê các sản phẩm thuộc phạm vi cung cấp của một nhà cung cấp
    Vector<Phone> getProductsBySupplier(const std::string& supplierId) const;

    // Nghiệp vụ nhập kho theo giao dịch đa tệp nguyên tử (FileTransaction):
    //  1. Kiểm tra mã phiếu IMP, nhà cung cấp, nhân viên và toàn bộ dòng chi tiết
    //  2. Lưu phiếu nhập vào StockReceipts.txt
    //  3. Cộng tồn kho và đồng bộ giá nhập mới nhất vào Products.txt qua PhoneService
    //  4. Hoàn nguyên toàn bộ tệp và RAM nếu bất kỳ bước nào thất bại
    bool receiveStock(ImportReceipt& receipt, std::string& errorMessage);
    bool receiveStock(ImportReceipt& receipt);
};

// ================= IMPLEMENTATION =================

// Kiểm tra hợp lệ thông tin nghiệp vụ của nhà cung cấp
inline bool SupplierService::validateSupplier(const Supplier& sup, std::string& errorMessage) const {
    if (!isValidID(sup.getID(), "SUP", errorMessage)) return false;
    if (StringHelper::trim(sup.getCompanyName()).empty()) {
        errorMessage = "Ten cong ty khong duoc de trong!";
        return false;
    }
    if (StringHelper::trim(sup.getPhoneNumber()).length() < 8) {
        errorMessage = "So dien thoai nha cung cap khong hop le (toi thieu 8 ky tu)!";
        return false;
    }
    return true;
}

inline SupplierService::SupplierService(SupplierRepository& sRepo,
                                         StockReceiptRepository& rRepo,
                                         PhoneService* pService)
    : supplierRepo(sRepo), receiptRepo(rRepo), phoneService(pService) {}

inline const Vector<Supplier>& SupplierService::getAllSuppliers() const {
    return supplierRepo.getAll();
}

inline Supplier* SupplierService::getSupplierById(const std::string& id) {
    return supplierRepo.findById(id);
}

inline Vector<Supplier> SupplierService::searchByName(const std::string& keyword) const {
    return supplierRepo.searchByCompanyName(keyword);
}

// Thêm nhà cung cấp mới
inline bool SupplierService::addSupplier(const Supplier& sup, std::string& errorMessage) {
    Supplier supplier = sup;
    if (supplier.getID().empty()) {
        Vector<std::string> existingIds;
        const Vector<Supplier>& suppliers = supplierRepo.getAll();
        for (int i = 0; i < suppliers.getSize(); ++i) {
            existingIds.push_back(suppliers[i].getID());
        }
        std::string generatedId;
        if (!IdGenerator::nextId("SUP", "", existingIds, generatedId, errorMessage)) {
            return false;
        }
        supplier.setID(generatedId);
    }
    if (!validateSupplier(supplier, errorMessage)) return false;

    if (supplierRepo.findById(supplier.getID()) != nullptr) {
        errorMessage = "Ma nha cung cap [" + supplier.getID() + "] da ton tai!";
        return false;
    }

    if (!supplierRepo.addSupplier(supplier)) {
        errorMessage = "Loi khi luu nha cung cap vao co so du lieu!";
        return false;
    }

    errorMessage = "Them nha cung cap thanh cong!";
    return true;
}

inline bool SupplierService::addSupplier(const Supplier& sup) {
    std::string err;
    return addSupplier(sup, err);
}

// Cập nhật nhà cung cấp
inline bool SupplierService::updateSupplier(const Supplier& updated, std::string& errorMessage) {
    if (supplierRepo.findById(updated.getID()) == nullptr) {
        errorMessage = "Khong tim thay nha cung cap [" + updated.getID() + "] de cap nhat!";
        return false;
    }
    if (!validateSupplier(updated, errorMessage)) return false;

    if (!supplierRepo.updateSupplier(updated)) {
        errorMessage = "Loi khi cap nhat nha cung cap!";
        return false;
    }
    errorMessage = "Cap nhat nha cung cap thanh cong!";
    return true;
}

inline bool SupplierService::updateSupplier(const Supplier& updated) {
    std::string err;
    return updateSupplier(updated, err);
}

// Xóa nhà cung cấp - từ chối nếu đang có phiếu nhập tham chiếu
inline bool SupplierService::deleteSupplier(const std::string& id, std::string& errorMessage) {
    if (supplierRepo.findById(id) == nullptr) {
        errorMessage = "Khong tim thay nha cung cap [" + id + "] de xoa!";
        return false;
    }

    // Kiểm tra tham chiếu phiếu nhập kho
    Vector<ImportReceipt> refs = receiptRepo.findBySupplierId(id);
    if (refs.getSize() > 0) {
        errorMessage = "Khong the xoa nha cung cap dang co phieu nhap kho tham chieu!";
        return false;
    }

    if (!supplierRepo.deleteSupplier(id)) {
        errorMessage = "Loi khi xoa nha cung cap!";
        return false;
    }
    errorMessage = "Xoa nha cung cap thanh cong!";
    return true;
}

inline bool SupplierService::deleteSupplier(const std::string& id) {
    std::string err;
    return deleteSupplier(id, err);
}

inline const Vector<ImportReceipt>& SupplierService::getAllReceipts() const {
    return receiptRepo.getAll();
}

inline ImportReceipt* SupplierService::getReceiptById(const std::string& id) {
    return receiptRepo.findById(id);
}

inline Vector<ImportReceipt> SupplierService::getReceiptsBySupplierId(const std::string& supplierId) const {
    return receiptRepo.findBySupplierId(supplierId);
}

// ==== QUAN HỆ NHÀ CUNG CẤP – SẢN PHẨM ====
// Xác thực quyền cung ứng sản phẩm dựa trên 2 nguồn bằng chứng hợp lệ:
// 1. Ánh xạ xác nhận trong tệp cấu hình Device/SupplierProducts.txt
// 2. Lịch sử giao dịch nhập kho thực tế trong StockReceipts.txt
// Lưu ý: sự trùng khớp thương hiệu chỉ dùng gợi ý UI, tuyệt đối không làm bằng chứng xác thực.
inline bool SupplierService::isProductSuppliedBy(const std::string& supplierId, const std::string& phoneId) const {
    Supplier* sup = const_cast<SupplierRepository&>(supplierRepo).findById(supplierId);
    if (sup == nullptr) return false;

    // 1. Kiểm tra File cấu hình liên kết xác nhận Device/SupplierProducts.txt (Confirmed Mapping)
    std::string mappingPath = PathHelper::resolveDataPath("Device/SupplierProducts.txt");
    std::ifstream mf(mappingPath);
    if (mf.is_open()) {
        std::string line;
        bool isFirstNonEmpty = true;
        int lineNum = 0;
        while (std::getline(mf, line)) {
            ++lineNum;
            if (lineNum == 1) StringHelper::stripUtf8Bom(line);
            if (!line.empty() && line.back() == '\r') line.pop_back();
            line = StringHelper::trim(line);
            if (line.empty() || line[0] == '#') continue;

            if (isFirstNonEmpty) {
                isFirstNonEmpty = false;
                auto kind = SchemaHelper::inspectFirstLine(
                    line,
                    SchemaHelper::SUPPLIER_PRODUCTS_HEADER,
                    {},
                    mappingPath,
                    [](const std::string& l) {
                        return SchemaHelper::looksLikePrefixedRecord(l, "SUP");
                    });
                if (kind != SchemaHelper::FirstLineKind::DATA_ROW) {
                    continue;
                }
            }

            Vector<std::string> parts = TextCodec::splitFields(line, '|');
            if (parts.getSize() >= 2) {
                if (StringHelper::trim(TextCodec::unescape(parts[0])) == supplierId &&
                    StringHelper::trim(TextCodec::unescape(parts[1])) == phoneId) {
                    return true;
                }
            }
        }
    }

    // 2. Kiểm tra lịch sử giao dịch nhập hàng thực tế (Historical Receipts)
    Vector<ImportReceipt> receipts = receiptRepo.findBySupplierId(supplierId);
    for (int i = 0; i < receipts.getSize(); ++i) {
        const Vector<OrderDetail>& details = receipts[i].getDetails();
        for (int j = 0; j < details.getSize(); ++j) {
            if (details[j].getPhoneId() == phoneId) {
                return true;
            }
        }
    }

    // Không tự gán nhà cung cấp khi chưa có bằng chứng (Không dùng Brand affinity làm bằng chứng)
    return false;
}

inline Vector<Phone> SupplierService::getProductsBySupplier(const std::string& supplierId) const {
    Vector<Phone> result;
    if (phoneService == nullptr) return result;
    const Vector<Phone>& allPhones = phoneService->getAllPhones();
    for (int i = 0; i < allPhones.getSize(); ++i) {
        if (isProductSuppliedBy(supplierId, allPhones[i].getID())) {
            result.push_back(allPhones[i]);
        }
    }
    return result;
}

// Nghiệp vụ nhập kho theo giao dịch nguyên tử đa tệp (FileTransaction):
// Bước 1: Kiểm tra toàn bộ dòng chi tiết trước khi phát sinh thay đổi dữ liệu
// Bước 2: Ghi phiếu nhập kho vào StockReceipts.txt
// Bước 3: Cộng tồn kho và đồng bộ giá nhập mới nhất xuống Products.txt
// Bước 4: Hoàn nguyên toàn bộ giao dịch (tệp và RAM) nếu bất kỳ bước nào thất bại
inline bool SupplierService::receiveStock(ImportReceipt& receipt, std::string& errorMessage) {
    if (receipt.getID().empty()) {
        Vector<std::string> existingIds;
        const Vector<ImportReceipt>& receipts = receiptRepo.getAll();
        for (int i = 0; i < receipts.getSize(); ++i) {
            existingIds.push_back(receipts[i].getID());
        }
        std::string generatedId;
        const std::string idDate = IdGenerator::currentDateKey();
        if (idDate.empty() ||
            !IdGenerator::nextId("IMP", idDate,
                                 existingIds, generatedId, errorMessage)) {
            if (errorMessage.empty()) errorMessage = "Không thể xác định ngày để sinh mã phiếu nhập.";
            return false;
        }
        receipt.setID(generatedId);
    } else if (!isValidID(receipt.getID(), "IMP", errorMessage, true)) {
        return false;
    }

    if (receiptRepo.findById(receipt.getID()) != nullptr) {
        errorMessage = "Ma phieu nhap [" + receipt.getID() + "] da ton tai!";
        return false;
    }

    if (supplierRepo.findById(receipt.getSupplierId()) == nullptr) {
        errorMessage = "Nha cung cap [" + receipt.getSupplierId() + "] khong ton tai!";
        return false;
    }

    if (receipt.getEmployeeId().empty()) {
        errorMessage = "Ma nhan vien khong duoc de trong!";
        return false;
    }

    const Vector<OrderDetail>& details = receipt.getDetails();
    if (details.getSize() == 0) {
        errorMessage = "Phieu nhap phai co it nhat mot san pham!";
        return false;
    }

    // BƯỚC 1: Kiểm tra toàn bộ dòng chi tiết trước khi mở giao dịch ghi dữ liệu
    for (int i = 0; i < details.getSize(); ++i) {
        if (details[i].getQuantity() <= 0) {
            errorMessage = "So luong san pham [" + details[i].getPhoneName() + "] phai lon hon 0!";
            return false;
        }
        if (details[i].getUnitPrice() < 0) {
            errorMessage = "Gia nhap san pham [" + details[i].getPhoneName() + "] khong duoc am!";
            return false;
        }
        // Kiểm tra mã sản phẩm phải tồn tại trong hệ thống
        if (phoneService != nullptr) {
            if (phoneService->getPhoneById(details[i].getPhoneId()) == nullptr) {
                errorMessage = "San pham ID [" + details[i].getPhoneId() + "] khong ton tai trong he thong!";
                return false;
            }
        }
        // Kiểm tra ràng buộc sản phẩm thuộc danh mục cung cấp của nhà cung cấp
        if (!isProductSuppliedBy(receipt.getSupplierId(), details[i].getPhoneId())) {
            errorMessage = "Sản phẩm [" + details[i].getPhoneName() + "] (" + details[i].getPhoneId() + 
                           ") không thuộc danh mục cung cấp của nhà cung cấp [" + receipt.getSupplierId() + "]!";
            return false;
        }
    }

    // GIAO DỊCH NGUYÊN TỬ VỚI FileTransaction
    FileTransaction tx;
    tx.addParticipant(receiptRepo.getFilePath());
    if (phoneService != nullptr) {
        tx.addParticipant(phoneService->getRepository().getFilePath());
    }
    tx.onRollback([this]() {
        this->receiptRepo.loadFromFile();
        if (this->phoneService != nullptr) {
            this->phoneService->reload();
        }
    });

    if (!tx.begin()) {
        errorMessage = "Không thể khởi tạo giao dịch cho nghiệp vụ nhập kho!";
        return false;
    }

    // BƯỚC 2: Lưu phiếu nhập kho
    if (!receiptRepo.addReceipt(receipt)) {
        tx.rollback();
        errorMessage = "Lỗi khi lưu phiếu nhập kho!";
        return false;
    }

    // BƯỚC 3: Tăng tồn kho từng sản phẩm
    if (phoneService != nullptr) {
        bool allSuccess = true;
        std::string stockErr;

        for (int i = 0; i < details.getSize(); ++i) {
            if (!phoneService->receiveStockWithCost(details[i].getPhoneId(),
                                                    details[i].getQuantity(),
                                                    details[i].getUnitPrice(),
                                                    stockErr)) {
                allSuccess = false;
                errorMessage = "Lỗi khi tăng tồn kho sản phẩm [" + details[i].getPhoneName() + "]: " + stockErr;
                break;
            }
        }

        // BƯỚC 4: Rollback nếu tăng kho bị lỗi
        if (!allSuccess) {
            tx.rollback();
            errorMessage += " | Đã hoàn nguyên giao dịch nhập kho.";
            return false;
        }
    }

    if (!tx.commit()) {
        errorMessage = "Lỗi khi hoàn tất giao dịch nhập kho!";
        return false;
    }

    errorMessage = "Nhập kho thành công! Phiếu nhập [" + receipt.getID() + "] đã được ghi nhận.";
    return true;
}

inline bool SupplierService::receiveStock(ImportReceipt& receipt) {
    std::string err;
    return receiveStock(receipt, err);
}

#endif // SUPPLIERSERVICE_H
