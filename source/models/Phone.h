/*
 * Tệp: Phone.h
 * Vai trò OOP: Lớp thực thể Sản phẩm điện thoại (Entity trung tâm của kho hàng và bán lẻ).
 *              Được hợp thành trong `CartItem` và tham chiếu qua mã sản phẩm từ `OrderDetail`,
 *              `Warranty`, `WarrantyRequest`. Đóng gói thông tin kỹ thuật, giá nhập/bán và
 *              nghiệp vụ kiểm soát tồn kho (`isAvailable`, `reduceStock`, `addStock`).
 * Định dạng tệp `Products.txt` (9 cột phân tách bằng '|', tương thích ngược bản ghi 7 cột cũ):
 *   id|phoneName|brand|operatingSystem|importPrice|sellingPrice|quantity|manufacturer|specifications
 */
#ifndef PHONE_H
#define PHONE_H

#include "../utils/StringHelper.h"
#include "../utils/TextCodec.h"
#include "Common.h"
#include <iostream>
#include <string>

// Thực thể sản phẩm điện thoại trong danh mục kinh doanh và tồn kho
class Phone {
private:
  std::string id;              // Mã sản phẩm
  std::string name;            // Tên sản phẩm
  std::string brand;           // Thương hiệu (Apple, Samsung, Oppo,...)
  std::string manufacturer;    // Nhà sản xuất
  std::string operatingSystem; // Hệ điều hành
  std::string specifications;  // Thông số kỹ thuật tóm tắt (lưu trong Products.txt)
  std::string detailedSpecifications; // Thông số kỹ thuật chi tiết nạp bổ sung từ tệp mô tả riêng
  double importPrice;          // Giá nhập hàng (VNĐ)
  double sellingPrice;         // Giá bán lẻ niêm yết (VNĐ)
  int quantity;                // Số lượng tồn kho hiện tại

public:
  Phone(); // Hàm dựng mặc định
  Phone(std::string id, std::string name, std::string brand, std::string os,
        double importPrice, double sellingPrice, int quantity,
        std::string manufacturer = "",
        std::string specs = ""); // Hàm dựng khởi tạo đầy đủ thông tin sản phẩm

  // Các phương thức truy xuất thuộc tính (Getters)
  std::string getID() const;                     // Lấy mã sản phẩm
  std::string getName() const;                   // Lấy tên sản phẩm
  std::string getBrand() const;                  // Lấy thương hiệu
  std::string getManufacturer() const;           // Lấy nhà sản xuất
  std::string getOperatingSystem() const;        // Lấy hệ điều hành
  std::string getSpecifications() const;         // Lấy thông số kỹ thuật tóm tắt
  std::string getDetailedSpecifications() const; // Lấy thông số kỹ thuật chi tiết
  double getImportPrice() const;                 // Lấy giá nhập
  double getSellingPrice() const;                // Lấy giá bán lẻ
  int getQuantity() const;                       // Lấy số lượng tồn kho

  // Các phương thức cập nhật thuộc tính (Setters)
  void setID(const std::string &id);       // Cập nhật mã sản phẩm
  void setName(const std::string &name);   // Cập nhật tên sản phẩm
  void setBrand(const std::string &brand); // Cập nhật thương hiệu
  void setManufacturer(
      const std::string &manufacturer);           // Cập nhật nhà sản xuất
  void setOperatingSystem(const std::string &os); // Cập nhật hệ điều hành
  void setSpecifications(
      const std::string &specs);      // Cập nhật thông số kỹ thuật tóm tắt
  void setDetailedSpecifications(const std::string &specs); // Cập nhật thông số kỹ thuật chi tiết
  void setImportPrice(double price);  // Cập nhật giá nhập
  void setSellingPrice(double price); // Cập nhật giá bán lẻ
  void setQuantity(int qty);          // Cập nhật số lượng tồn kho

  // Nghiệp vụ quản lý tồn kho
  bool isAvailable() const; // Kiểm tra sản phẩm còn hàng trong kho (quantity > 0)
  bool reduceStock(
      int qty); // Trừ tồn kho khi bán hàng; trả về false nếu số lượng không hợp lệ hoặc không đủ hàng
  void addStock(int qty); // Cộng thêm tồn kho khi nhập hàng hoặc hoàn kho (chỉ nhận qty > 0)

  // Tuần tự hóa thành dòng 9 cột lưu tệp Products.txt
  std::string toFileString() const;

  // Factory Method: phân tích dòng từ Products.txt thành đối tượng Phone (hỗ trợ cả 7 và 9 cột)
  static Phone fromFileLine(const std::string& line);
};

// ================= CÀI ĐẶT LỚP PHONE =================

inline Phone::Phone()
    : id(""), name(""), brand(""), manufacturer(""), operatingSystem(""),
      specifications(""), detailedSpecifications(""), importPrice(0.0),
      sellingPrice(0.0), quantity(0) {}

inline Phone::Phone(std::string id, std::string name, std::string brand,
                    std::string os, double importPrice, double sellingPrice,
                    int quantity, std::string manufacturer, std::string specs)
    : id(id), name(name), brand(brand), manufacturer(manufacturer),
      operatingSystem(os), specifications(specs), detailedSpecifications(""),
      importPrice(importPrice), sellingPrice(sellingPrice), quantity(quantity) {}

inline std::string Phone::getID() const { return id; }
inline std::string Phone::getName() const { return name; }
inline std::string Phone::getBrand() const { return brand; }
inline std::string Phone::getManufacturer() const { return manufacturer; }
inline std::string Phone::getOperatingSystem() const { return operatingSystem; }
inline std::string Phone::getSpecifications() const { return specifications; }
inline std::string Phone::getDetailedSpecifications() const {
  return detailedSpecifications;
}
inline double Phone::getImportPrice() const { return importPrice; }
inline double Phone::getSellingPrice() const { return sellingPrice; }
inline int Phone::getQuantity() const { return quantity; }

inline void Phone::setID(const std::string &id) { this->id = id; }
inline void Phone::setName(const std::string &name) { this->name = name; }
inline void Phone::setBrand(const std::string &brand) { this->brand = brand; }
inline void Phone::setManufacturer(const std::string &manufacturer) {
  this->manufacturer = manufacturer;
}
inline void Phone::setOperatingSystem(const std::string &os) {
  this->operatingSystem = os;
}
inline void Phone::setSpecifications(const std::string &specs) {
  this->specifications = specs;
}
inline void Phone::setDetailedSpecifications(const std::string &specs) {
  detailedSpecifications = specs;
}
inline void Phone::setImportPrice(double price) { this->importPrice = price; }
inline void Phone::setSellingPrice(double price) { this->sellingPrice = price; }
inline void Phone::setQuantity(int qty) { this->quantity = qty; }

inline bool Phone::isAvailable() const { return quantity > 0; }

// Trừ tồn kho an toàn: từ chối nếu qty <= 0 hoặc vượt quá lượng tồn hiện tại
inline bool Phone::reduceStock(int qty) {
  if (qty <= 0 || qty > quantity) {
    return false;
  }
  quantity -= qty;
  return true;
}

// Cộng tồn kho an toàn: bỏ qua giá trị không dương
inline void Phone::addStock(int qty) {
  if (qty > 0) {
    quantity += qty;
  }
}

// Xuất dòng chuẩn 9 cột vào Products.txt (giá nguyên VNĐ, mã hóa ký tự đặc biệt qua TextCodec):
// id|phoneName|brand|operatingSystem|importPrice|sellingPrice|quantity|manufacturer|specifications
inline std::string Phone::toFileString() const {
  return TextCodec::escapeField(id) + "|" +
         TextCodec::escapeField(name) + "|" +
         TextCodec::escapeField(brand) + "|" +
         TextCodec::escapeField(operatingSystem) + "|" +
         StringHelper::formatMoneyDisk(importPrice) + "|" +
         StringHelper::formatMoneyDisk(sellingPrice) + "|" +
         std::to_string(quantity) + "|" +
         TextCodec::escapeField(manufacturer) + "|" +
         TextCodec::escapeField(specifications);
}

// Factory Method: đọc dòng từ Products.txt (tương thích ngược bản ghi 7 cột cũ và 9 cột mới)
inline Phone Phone::fromFileLine(const std::string& line) {
  Vector<std::string> parts = TextCodec::splitFields(line, '|');
  if (parts.getSize() < 7) return Phone(); // Dòng thiếu số cột tối thiểu

  Phone p;
  p.setID(StringHelper::trim(TextCodec::unescape(parts[0])));
  p.setName(TextCodec::unescape(parts[1]));
  p.setBrand(TextCodec::unescape(parts[2]));
  p.setOperatingSystem(TextCodec::unescape(parts[3]));
  p.setImportPrice(StringHelper::parsePrice(parts[4]));
  p.setSellingPrice(StringHelper::parsePrice(parts[5]));
  try {
    p.setQuantity(std::stoi(StringHelper::trim(parts[6])));
  } catch (...) {
    return Phone();
  }
  if (parts.getSize() >= 8) p.setManufacturer(TextCodec::unescape(parts[7]));
  if (parts.getSize() >= 9) p.setSpecifications(TextCodec::unescape(parts[8]));
  return p;
}

#endif // PHONE_H
