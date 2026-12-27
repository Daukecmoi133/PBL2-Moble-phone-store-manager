/**
 * @file EmployeeRepository.h
 * @brief Tầng truy xuất dữ liệu nhân viên đa hình (Employee: Admin, Sales, Warehouse).
 *
 * - Tệp dữ liệu quản lý: `data/people/Employee.txt` (13 cột theo `SchemaHelper::EMPLOYEES_HEADER`).
 * - Cấu trúc lưu trên RAM: `Vector<Employee*>` nhằm hỗ trợ đa hình cho các lớp con của `Employee`.
 * - An toàn bộ nhớ & quyền sở hữu (Ownership): Repository sở hữu toàn bộ con trỏ `Employee*`;
 *   cấm sao chép (deleted copy constructor/assignment) để tránh shallow copy và double-free;
 *   chỉ giải phóng (`delete`) con trỏ cũ hoặc bị xóa SAU KHI `saveToFile()` thành công;
 *   destructor gọi `clearMemory()` để thu hồi toàn bộ bộ nhớ động.
 * - Cơ chế toàn vẹn dữ liệu: Ghi nguyên tử (Atomic Write qua `FileHelper::atomicWrite`),
 *   rollback con trỏ/snapshot RAM khi ghi tệp lỗi, xử lý UTF-8 BOM và tương thích ngược
 *   schema header V0/V1 qua `SchemaHelper::inspectFirstLine`.
 */
#ifndef EMPLOYEEREPOSITORY_H
#define EMPLOYEEREPOSITORY_H

#include <iostream>
#include <fstream>
#include <string>
#include "../models/Employee.h"
#include "../core/Vector.h"
#include "../utils/StringHelper.h"
#include "../utils/PathHelper.h"
#include "../utils/FileHelper.h"
#include "../utils/SchemaHelper.h"

/**
 * @class EmployeeRepository
 * @brief Quản lý nạp, lưu và CRUD danh sách nhân viên đa hình từ tệp `Employee.txt`.
 *
 * Các phép tra cứu theo ID, username, số điện thoại và chức vụ có độ phức tạp tuyến tính O(N).
 */
class EmployeeRepository {
private:
    std::string filePath;        // Đường dẫn đã chuẩn hóa tới Employee.txt
    Vector<Employee*> employees; // Danh sách con trỏ nhân viên đa hình trên RAM (Repository sở hữu)
    bool loadAttempted = false;  // Cờ đánh dấu đã gọi loadFromFile() hay chưa
    bool loadSucceeded = false;  // Cờ đánh dấu lần nạp gần nhất thành công hay thất bại

    // Giải phóng toàn bộ đối tượng Employee* trên heap và làm rỗng danh sách (O(N))
    void clearMemory();

    // Tạo tệp Employee.txt mới kèm dòng tiêu đề chuẩn 13 cột
    bool createEmptyFile() const;

public:
    // Khởi tạo Repository và chuẩn hóa đường dẫn tệp qua PathHelper
    EmployeeRepository(std::string path = "data/people/Employee.txt");

    // Hàm hủy: giải phóng toàn bộ bộ nhớ động đang sở hữu để tránh memory leak
    ~EmployeeRepository();

    // Cấm sao chép nông (shallow copy) nhằm ngăn chặn lỗi double-free con trỏ Employee*
    EmployeeRepository(const EmployeeRepository&) = delete;
    EmployeeRepository& operator=(const EmployeeRepository&) = delete;

    // Nạp dữ liệu nhân viên từ tệp vào RAM (O(N)); xử lý UTF-8 BOM, CRLF và kiểm tra schema V0/V1
    bool loadFromFile();

    // Ghi toàn bộ danh sách RAM xuống tệp qua cơ chế Atomic Write (O(N))
    bool saveToFile() const;
    const std::string& getFilePath() const { return filePath; }

    // Trả về true nếu đã gọi loadFromFile() nhưng không đọc/tạo được tệp dữ liệu
    // (dùng để tầng xác thực báo lỗi lưu trữ thay vì hiểu nhầm là tài khoản không tồn tại)
    bool hasLoadError() const { return loadAttempted && !loadSucceeded; }

    // Truy xuất toàn bộ danh sách con trỏ nhân viên trên RAM (O(1))
    const Vector<Employee*>& getAll() const;
    Vector<Employee*>& getAll();

    // Tìm nhân viên theo ID (O(N))
    Employee* findById(const std::string& id);
    const Employee* findById(const std::string& id) const;

    // Tìm nhân viên theo tên đăng nhập username (O(N))
    Employee* findByUsername(const std::string& username);
    const Employee* findByUsername(const std::string& username) const;

    // Tìm nhân viên theo số điện thoại định danh (O(N))
    Employee* findByPhone(const std::string& phone);
    const Employee* findByPhone(const std::string& phone) const;

    // Lọc danh sách con trỏ nhân viên theo vai trò/chức vụ (O(N), không chuyển giao ownership)
    Vector<Employee*> findByRole(RoleType role) const;

    // Thêm nhân viên mới (O(N)): nhận ownership nếu trả về true; rollback RAM nếu ghi đĩa thất bại
    bool addEmployee(Employee* emp);
    // Cập nhật nhân viên (O(N)): nhận ownership con trỏ mới và chỉ delete con trỏ cũ sau khi ghi đĩa thành công
    bool updateEmployee(Employee* updatedEmp);
    // Xóa nhân viên theo ID (O(N)): rollback snapshot RAM nếu ghi đĩa lỗi, chỉ delete sau khi lưu thành công
    bool deleteEmployee(const std::string& id);

    // Kiểm tra ID / số điện thoại có tồn tại trong danh sách hay không (O(N))
    bool existsById(const std::string& id) const;
    bool existsByPhone(const std::string& phone) const;
};

// ================= CÀI ĐẶT CHI TIẾT =================

// Giải phóng toàn bộ con trỏ Employee* mà Repository đang sở hữu (O(N))
inline void EmployeeRepository::clearMemory() {
    for (int i = 0; i < employees.getSize(); ++i) {
        delete employees[i];
        employees[i] = nullptr;
    }
    employees.clear();
}

// Tạo tệp Employee.txt mới với dòng tiêu đề chuẩn 13 cột
inline bool EmployeeRepository::createEmptyFile() const {
    return FileHelper::createEmptyFileWithHeader(
        filePath,
        SchemaHelper::EMPLOYEES_HEADER
    );
}

inline EmployeeRepository::EmployeeRepository(std::string path)
    : filePath(PathHelper::resolveDataPath(path)) {}

inline EmployeeRepository::~EmployeeRepository() {
    clearMemory();
}

// Nạp dữ liệu từ Employee.txt vào RAM (O(N)):
// - Giải phóng bộ nhớ cũ trước khi nạp lại để tránh rò rỉ bộ nhớ.
// - Loại bỏ UTF-8 BOM, kiểm tra schema chuẩn và legacy (V1/V0) qua SchemaHelper.
// - Khởi tạo đúng lớp con (Admin/Sales/Warehouse) qua hàm factory Employee::fromFileLine().
inline bool EmployeeRepository::loadFromFile() {
    loadAttempted = true;
    loadSucceeded = false;
    std::ifstream file(filePath);
    if (!file.is_open()) {
        std::cerr << "[Canh bao] Khong the mo file: " << filePath
                  << ". Dang tao file moi..." << std::endl;
        loadSucceeded = createEmptyFile();
        return loadSucceeded;
    }

    clearMemory();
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
                SchemaHelper::EMPLOYEES_HEADER,
                {SchemaHelper::EMPLOYEES_V1_HEADER,
                 SchemaHelper::EMPLOYEES_V1_HEADER_LOWER,
                 SchemaHelper::EMPLOYEES_V0_HEADER},
                filePath,
                [](const std::string& l) {
                    return SchemaHelper::looksLikePrefixedRecord(l, "EMP");
                });
            if (kind != SchemaHelper::FirstLineKind::DATA_ROW) {
                continue;
            }
        }

        try {
            // Employee::fromFileLine() trả về Employee* đúng subclass (Admin/Sales/Warehouse)
            Employee* emp = Employee::fromFileLine(line);
            if (emp != nullptr) {
                if (!emp->getAccount().isPasswordHashed()) {
                    std::cerr << "[CANH BAO AN NINH STARTUP] Nhan vien '" << emp->getAccount().getUsername()
                              << "' (ID: " << emp->getID() << ") trong " << filePath
                              << " dang luu mat khau chua bam! Yeu cau cap nhat mat khau ngay lap tuc.\n";
                }
                employees.push_back(emp);
            } else {
                std::cerr << "[Canh bao] Role khong hop le tai dong " << lineNum
                          << " trong " << filePath << std::endl;
            }
        } catch (const std::exception& e) {
            std::cerr << "[Canh bao] Loi doc dong " << lineNum
                      << " trong " << filePath << ": " << e.what() << std::endl;
        } catch (...) {
            std::cerr << "[Canh bao] Loi khong xac dinh tai dong " << lineNum
                      << " trong " << filePath << std::endl;
        }
    }
    file.close();
    loadSucceeded = true;
    return true;
}

// Ghi toàn bộ danh sách nhân viên xuống tệp qua Atomic Write (O(N))
inline bool EmployeeRepository::saveToFile() const {
    return FileHelper::atomicWrite(filePath, [&](std::ofstream& file) {
        // Ghi dòng tiêu đề khớp định dạng Employee::toFileString() (13 cột)
        file << SchemaHelper::EMPLOYEES_HEADER << "\n";
        for (int i = 0; i < employees.getSize(); ++i) {
            if (employees[i] != nullptr) {
                file << employees[i]->toFileString() << "\n";
            }
        }
        return file.good();
    });
}

inline const Vector<Employee*>& EmployeeRepository::getAll() const { return employees; }
inline Vector<Employee*>& EmployeeRepository::getAll() { return employees; }

// Tìm Employee theo ID (duyệt tuyến tính O(N))
inline Employee* EmployeeRepository::findById(const std::string& id) {
    for (int i = 0; i < employees.getSize(); ++i) {
        if (employees[i] && employees[i]->getID() == id) return employees[i];
    }
    return nullptr;
}

inline const Employee* EmployeeRepository::findById(const std::string& id) const {
    for (int i = 0; i < employees.getSize(); ++i) {
        if (employees[i] && employees[i]->getID() == id) return employees[i];
    }
    return nullptr;
}

// Tìm Employee theo username (duyệt tuyến tính O(N))
inline Employee* EmployeeRepository::findByUsername(const std::string& username) {
    for (int i = 0; i < employees.getSize(); ++i) {
        if (employees[i] && employees[i]->getAccount().getUsername() == username)
            return employees[i];
    }
    return nullptr;
}

inline const Employee* EmployeeRepository::findByUsername(const std::string& username) const {
    for (int i = 0; i < employees.getSize(); ++i) {
        if (employees[i] && employees[i]->getAccount().getUsername() == username)
            return employees[i];
    }
    return nullptr;
}

// Tìm Employee theo số điện thoại (duyệt tuyến tính O(N))
inline Employee* EmployeeRepository::findByPhone(const std::string& phone) {
    for (int i = 0; i < employees.getSize(); ++i) {
        if (employees[i] && employees[i]->getPhoneNumber() == phone)
            return employees[i];
    }
    return nullptr;
}

inline const Employee* EmployeeRepository::findByPhone(const std::string& phone) const {
    for (int i = 0; i < employees.getSize(); ++i) {
        if (employees[i] && employees[i]->getPhoneNumber() == phone)
            return employees[i];
    }
    return nullptr;
}

inline bool EmployeeRepository::existsByPhone(const std::string& phone) const {
    return findByPhone(phone) != nullptr;
}

// Lọc nhân viên theo chức vụ (Admin / Sales / Warehouse), độ phức tạp O(N)
inline Vector<Employee*> EmployeeRepository::findByRole(RoleType role) const {
    Vector<Employee*> result;
    for (int i = 0; i < employees.getSize(); ++i) {
        if (employees[i] && employees[i]->getRoleType() == role) {
            result.push_back(employees[i]);
        }
    }
    return result;
}

// Thêm nhân viên mới: chỉ tiếp nhận ownership khi lưu tệp thành công; rollback RAM nếu ghi đĩa thất bại
inline bool EmployeeRepository::addEmployee(Employee* emp) {
    if (emp == nullptr) return false;
    if (existsById(emp->getID())) {
        std::cerr << "[Canh bao] ID nhan vien da ton tai: " << emp->getID() << std::endl;
        return false;
    }
    employees.push_back(emp);
    if (!saveToFile()) {
        employees.removeAt(employees.getSize() - 1); // Khôi phục RAM nếu ghi tệp thất bại
        return false;
    }
    return true;
}

// Cập nhật nhân viên theo ID: rollback về con trỏ cũ nếu ghi đĩa lỗi;
// chỉ delete oldEmp sau khi saveToFile() thành công và đảm bảo oldEmp != updatedEmp để tránh self-delete
inline bool EmployeeRepository::updateEmployee(Employee* updatedEmp) {
    if (updatedEmp == nullptr) return false;
    for (int i = 0; i < employees.getSize(); ++i) {
        if (employees[i] && employees[i]->getID() == updatedEmp->getID()) {
            Employee* oldEmp = employees[i];
            employees[i] = updatedEmp;
            if (!saveToFile()) {
                employees[i] = oldEmp; // Khôi phục con trỏ cũ trên RAM
                return false;
            }
            if (oldEmp != updatedEmp) {
                delete oldEmp; // Chỉ giải phóng con trỏ cũ sau khi ghi tệp thành công (tránh self-delete/double-free)
            }
            return true;
        }
    }
    std::cerr << "[Canh bao] Khong tim thay ID de cap nhat: " << updatedEmp->getID() << std::endl;
    return false;
}

// Xóa nhân viên theo ID: lưu snapshot RAM để rollback khi ghi đĩa lỗi;
// chỉ gọi delete target sau khi saveToFile() thành công để tránh dangling pointer
inline bool EmployeeRepository::deleteEmployee(const std::string& id) {
    for (int i = 0; i < employees.getSize(); ++i) {
        if (employees[i] && employees[i]->getID() == id) {
            Employee* target = employees[i];
            Vector<Employee*> backup = employees;
            employees.removeAt(i);
            if (!saveToFile()) {
                employees = backup; // Khôi phục snapshot RAM khi ghi tệp thất bại
                return false;
            }
            delete target; // Chỉ giải phóng bộ nhớ động sau khi lưu tệp thành công
            return true;
        }
    }
    std::cerr << "[Canh bao] Khong tim thay ID de xoa: " << id << std::endl;
    return false;
}

inline bool EmployeeRepository::existsById(const std::string& id) const {
    return findById(id) != nullptr;
}

#endif // EMPLOYEEREPOSITORY_H
