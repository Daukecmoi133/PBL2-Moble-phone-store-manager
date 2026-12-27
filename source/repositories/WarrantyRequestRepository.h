/**
 * @file WarrantyRequestRepository.h
 * @brief Tầng truy xuất dữ liệu yêu cầu bảo hành của khách hàng (WarrantyRequest).
 *
 * - Tệp dữ liệu quản lý: `data/PAY/WarrantyRequests.txt` (11 cột theo
 *   `SchemaHelper::WARRANTY_REQUESTS_HEADER`).
 * - Cấu trúc lưu trên RAM: `Vector<WarrantyRequest>` (lưu trực tiếp theo giá trị).
 * - Cơ chế toàn vẹn dữ liệu: Ghi nguyên tử (Atomic Write qua `FileHelper::atomicWrite`) và
 *   rollback snapshot RAM khi ghi đĩa thất bại; lọc UTF-8 BOM và kiểm tra header qua
 *   `SchemaHelper::inspectFirstLine`; đặc biệt tự động sao lưu tệp gốc sang
 *   `<file>.corrupt_<YYYYMMDD_HHMMSS>` một lần trước khi ghi đè nếu lần nạp phát hiện dòng hỏng.
 */
#ifndef WARRANTYREQUESTREPOSITORY_H
#define WARRANTYREQUESTREPOSITORY_H

#include <iostream>
#include <fstream>
#include <string>
#include <ctime>
#include <filesystem>
#include "../models/WarrantyRequest.h"
#include "../core/Vector.h"
#include "../utils/StringHelper.h"
#include "../utils/PathHelper.h"
#include "../utils/FileHelper.h"
#include "../utils/SchemaHelper.h"

/**
 * @class WarrantyRequestRepository
 * @brief Quản lý nạp, lưu và truy vấn danh sách yêu cầu bảo hành trên tệp `WarrantyRequests.txt`.
 *
 * Các phép tìm kiếm theo ID, khách hàng, cặp (orderId, phoneId) và đếm phiếu đang mở có độ phức tạp O(N).
 */
class WarrantyRequestRepository {
private:
    std::string filePath;             // Đường dẫn đã chuẩn hóa tới WarrantyRequests.txt
    Vector<WarrantyRequest> requests; // Danh sách yêu cầu bảo hành trên RAM
    mutable int errorLinesCount;      // Số dòng bị lỗi định dạng trong lần loadFromFile() gần nhất
    mutable bool hasBackedUpCorrupt;  // Cờ đảm bảo chỉ sao lưu tệp corrupt tối đa 1 lần mỗi phiên chạy

    // Tạo tệp WarrantyRequests.txt mới kèm header chuẩn 11 cột khi tệp chưa tồn tại
    bool createEmptyFile() const;

public:
    // Khởi tạo Repository và chuẩn hóa đường dẫn tệp qua PathHelper
    WarrantyRequestRepository(std::string path = "data/PAY/WarrantyRequests.txt");

    // Nạp toàn bộ yêu cầu bảo hành từ tệp vào RAM (O(N)); xử lý UTF-8 BOM, CRLF, kiểm tra header và đếm dòng lỗi
    bool loadFromFile();

    // Ghi toàn bộ danh sách RAM xuống tệp qua Atomic Write (O(N)); tự sao lưu tệp gốc trước nếu có dòng lỗi
    bool saveToFile() const;

    const std::string& getFilePath() const { return filePath; }
    int getErrorLinesCount() const { return errorLinesCount; }
    bool isCorruptBackedUp() const { return hasBackedUpCorrupt; }

    // Truy xuất toàn bộ danh sách yêu cầu bảo hành trên RAM (O(1))
    const Vector<WarrantyRequest>& getAll() const;
    Vector<WarrantyRequest>& getAll();

    // Tìm yêu cầu bảo hành theo ID (O(N))
    WarrantyRequest* findById(const std::string& id);
    const WarrantyRequest* findById(const std::string& id) const;

    // Lọc các yêu cầu bảo hành của một khách hàng (O(N))
    Vector<WarrantyRequest> findByCustomerId(const std::string& customerId) const;
    // Lọc các yêu cầu bảo hành theo cặp mã đơn hàng và mã sản phẩm (O(N))
    Vector<WarrantyRequest> findByOrderAndPhone(const std::string& orderId, const std::string& phoneId) const;
    // Đếm số yêu cầu đang mở (RECEIVED hoặc PROCESSING) theo đơn hàng và sản phẩm (O(N))
    int countOpenByOrderAndPhone(const std::string& orderId, const std::string& phoneId) const;

    // Thêm và cập nhật yêu cầu bảo hành kèm rollback snapshot RAM nếu ghi đĩa thất bại (O(N))
    bool addRequest(const WarrantyRequest& request);
    bool updateRequest(const WarrantyRequest& updatedRequest);
    // Kiểm tra mã yêu cầu bảo hành đã tồn tại hay chưa (O(N))
    bool existsById(const std::string& id) const;
};

// ================= CÀI ĐẶT CHI TIẾT =================

// Tạo tệp WarrantyRequests.txt mới với dòng tiêu đề chuẩn 11 cột
inline bool WarrantyRequestRepository::createEmptyFile() const {
    return FileHelper::createEmptyFileWithHeader(
        filePath,
        SchemaHelper::WARRANTY_REQUESTS_HEADER
    );
}

inline WarrantyRequestRepository::WarrantyRequestRepository(std::string path)
    : filePath(PathHelper::resolveDataPath(path)),
      errorLinesCount(0),
      hasBackedUpCorrupt(false) {}

// Nạp dữ liệu từ WarrantyRequests.txt vào RAM (O(N)):
// - Tự tạo tệp rỗng kèm header nếu chưa tồn tại.
// - Lọc UTF-8 BOM, kiểm tra header qua SchemaHelper; đếm các dòng lỗi vào errorLinesCount để kích hoạt sao lưu an toàn khi ghi.
inline bool WarrantyRequestRepository::loadFromFile() {
    errorLinesCount = 0;
    std::ifstream file(filePath);
    if (!file.is_open()) {
        return createEmptyFile();
    }

    requests.clear();
    std::string line;
    bool isFirstNonEmpty = true;
    int lineNum = 0;

    while (std::getline(file, line)) {
        ++lineNum;
        if (lineNum == 1) StringHelper::stripUtf8Bom(line);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (StringHelper::trim(line).empty()) continue;

        if (isFirstNonEmpty) {
            isFirstNonEmpty = false;
            auto kind = SchemaHelper::inspectFirstLine(
                line,
                SchemaHelper::WARRANTY_REQUESTS_HEADER,
                {},
                filePath,
                [](const std::string& l) {
                    return SchemaHelper::looksLikePrefixedRecord(l, "WREQ");
                });
            if (kind != SchemaHelper::FirstLineKind::DATA_ROW) {
                continue;
            }
        }

        try {
            WarrantyRequest req = WarrantyRequest::fromFileLine(line);
            if (!req.getId().empty()) {
                requests.push_back(req);
            } else {
                errorLinesCount++;
                std::cerr << "[Canh bao] Dong loi dinh dang tai dong " << lineNum
                          << " trong " << filePath << std::endl;
            }
        } catch (const std::exception& e) {
            errorLinesCount++;
            std::cerr << "[Canh bao] Loi doc dong " << lineNum
                      << " trong " << filePath << ": " << e.what() << std::endl;
        } catch (...) {
            errorLinesCount++;
            std::cerr << "[Canh bao] Loi khong xac dinh tai dong " << lineNum
                      << " trong " << filePath << std::endl;
        }
    }
    file.close();
    return true;
}

// Ghi toàn bộ yêu cầu bảo hành xuống tệp qua Atomic Write (O(N))
inline bool WarrantyRequestRepository::saveToFile() const {
    // AN TOÀN DỮ LIỆU: Nếu có dòng lỗi khi nạp và chưa từng sao lưu trong lần chạy này,
    // sao lưu file gốc thành <file>.corrupt_<YYYYMMDD_HHMMSS> trước lần ghi đè đầu tiên.
    if (errorLinesCount > 0 && !hasBackedUpCorrupt) {
        std::error_code ec;
        if (std::filesystem::exists(filePath, ec)) {
            time_t now = time(nullptr);
            tm* lt = localtime(&now);
            char timeBuf[32];
            strftime(timeBuf, sizeof(timeBuf), "%Y%m%d_%H%M%S", lt);
            std::string backupPath = filePath + ".corrupt_" + std::string(timeBuf);

            std::filesystem::copy_file(filePath, backupPath,
                std::filesystem::copy_options::overwrite_existing, ec);
            if (!ec) {
                std::cerr << "[WarrantyRequestRepository] Phat hien " << errorLinesCount
                          << " dong loi khi doc. Da sao luu file goc truoc lan saveToFile dau tien: "
                          << backupPath << std::endl;
            }
        }
        hasBackedUpCorrupt = true; // Chỉ thực hiện một lần mỗi lần chạy
    }

    return FileHelper::atomicWrite(filePath, [&](std::ofstream& file) {
        file << SchemaHelper::WARRANTY_REQUESTS_HEADER << "\n";
        for (int i = 0; i < requests.getSize(); ++i) {
            file << requests[i].toFileString() << "\n";
        }
        return file.good();
    });
}

inline const Vector<WarrantyRequest>& WarrantyRequestRepository::getAll() const {
    return requests;
}

inline Vector<WarrantyRequest>& WarrantyRequestRepository::getAll() {
    return requests;
}

// Tìm yêu cầu bảo hành theo ID (duyệt tuyến tính O(N))
inline WarrantyRequest* WarrantyRequestRepository::findById(const std::string& id) {
    for (int i = 0; i < requests.getSize(); ++i) {
        if (requests[i].getId() == id) return &requests[i];
    }
    return nullptr;
}

inline const WarrantyRequest* WarrantyRequestRepository::findById(const std::string& id) const {
    for (int i = 0; i < requests.getSize(); ++i) {
        if (requests[i].getId() == id) return &requests[i];
    }
    return nullptr;
}

// Lọc yêu cầu bảo hành theo mã khách hàng (O(N))
inline Vector<WarrantyRequest> WarrantyRequestRepository::findByCustomerId(const std::string& customerId) const {
    Vector<WarrantyRequest> result;
    for (int i = 0; i < requests.getSize(); ++i) {
        if (requests[i].getCustomerId() == customerId) {
            result.push_back(requests[i]);
        }
    }
    return result;
}

// Lọc yêu cầu bảo hành theo cặp mã đơn hàng và mã sản phẩm (O(N))
inline Vector<WarrantyRequest> WarrantyRequestRepository::findByOrderAndPhone(const std::string& orderId, const std::string& phoneId) const {
    Vector<WarrantyRequest> result;
    for (int i = 0; i < requests.getSize(); ++i) {
        if (requests[i].getOrderId() == orderId && requests[i].getPhoneId() == phoneId) {
            result.push_back(requests[i]);
        }
    }
    return result;
}

// Đếm số yêu cầu bảo hành đang mở (RECEIVED / PROCESSING) theo đơn hàng và sản phẩm (O(N))
inline int WarrantyRequestRepository::countOpenByOrderAndPhone(const std::string& orderId, const std::string& phoneId) const {
    int count = 0;
    for (int i = 0; i < requests.getSize(); ++i) {
        if (requests[i].getOrderId() == orderId && requests[i].getPhoneId() == phoneId) {
            WarrantyStatus st = requests[i].getStatus();
            if (st == WarrantyStatus::RECEIVED || st == WarrantyStatus::PROCESSING) {
                count++;
            }
        }
    }
    return count;
}

// Thêm yêu cầu bảo hành mới (rollback snapshot RAM nếu ghi tệp thất bại)
inline bool WarrantyRequestRepository::addRequest(const WarrantyRequest& request) {
    if (existsById(request.getId())) {
        std::cerr << "[Canh bao] ID yeu cau bao hanh da ton tai: " << request.getId() << std::endl;
        return false;
    }
    Vector<WarrantyRequest> backup = requests;
    requests.push_back(request);
    if (!saveToFile()) {
        requests = backup; // Khôi phục snapshot RAM khi ghi tệp thất bại
        return false;
    }
    return true;
}

// Cập nhật yêu cầu bảo hành theo ID (rollback snapshot RAM nếu ghi tệp thất bại)
inline bool WarrantyRequestRepository::updateRequest(const WarrantyRequest& updatedRequest) {
    for (int i = 0; i < requests.getSize(); ++i) {
        if (requests[i].getId() == updatedRequest.getId()) {
            Vector<WarrantyRequest> backup = requests;
            requests[i] = updatedRequest;
            if (!saveToFile()) {
                requests = backup; // Khôi phục snapshot RAM khi ghi tệp thất bại
                return false;
            }
            return true;
        }
    }
    std::cerr << "[Canh bao] Khong tim thay yeu cau bao hanh ID de cap nhat: " << updatedRequest.getId() << std::endl;
    return false;
}

inline bool WarrantyRequestRepository::existsById(const std::string& id) const {
    return findById(id) != nullptr;
}

#endif // WARRANTYREQUESTREPOSITORY_H
