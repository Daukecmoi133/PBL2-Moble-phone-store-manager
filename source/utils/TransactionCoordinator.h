#ifndef TRANSACTION_COORDINATOR_H
#define TRANSACTION_COORDINATOR_H

#include "../core/Stack.h"
#include "../core/Vector.h"
#include "FileHelper.h"
#include "StringHelper.h"
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <sstream>
#include <string>


/**
 * @file TransactionCoordinator.h
 * @brief Bộ điều phối giao dịch đa tệp (Multi-file Transaction Coordinator) bảo đảm
 *        tính nguyên tử (Atomicity) và bền vững (Durability) khi ghi đồng thời nhiều tệp.
 *
 * Kiến trúc kỹ thuật cốt lõi:
 *  1. Máy trạng thái 3 bước ghi trên Transaction Manifest (`.tx_manifest`):
 *     - `PREPARING`: Đang tạo các bản sao lưu snapshot bền vững (`.tx_bak`).
 *     - `ACTIVE`:    Toàn bộ snapshot đã đồng bộ xuống đĩa; giao dịch đang thực thi.
 *     - `COMMITTED`: Commit Marker không thể đảo ngược đánh dấu mọi bước ghi đã xong 100%.
 *  2. Durable Snapshot & RAII Rollback:
 *     - Snapshot được tạo qua tệp tạm `.tx_bak.tmp`, ép ghi đĩa (`flushFile`) rồi đổi tên nguyên tử.
 *     - Khi rollback (chủ động hoặc tự động trong destructor), khôi phục tệp đĩa và chạy
 *       các callback hoàn nguyên RAM theo thứ tự ngược (`Stack` LIFO).
 *  3. Crash Recovery 3 kịch bản chống rollback nhầm khi khởi động lại:
 *     - `COMMITTED`: Tuyệt đối không rollback, bảo toàn dữ liệu mới và chỉ dọn snapshot thừa.
 *     - `ACTIVE`:    Bắt buộc rollback toàn bộ tệp về bản snapshot trước giao dịch.
 *     - `PREPARING`: Tệp gốc chưa bị sửa đổi; hủy snapshot dở dang và không restore từ bản hỏng.
 */
class FileTransaction {
public:
  /// Mô tả một tệp dữ liệu tham gia vào phiên giao dịch đa tệp.
  struct ParticipantRecord {
    std::string originalPath;  ///< Đường dẫn tệp dữ liệu chính.
    std::string backupPath;    ///< Đường dẫn tệp snapshot dự phòng (`.tx_bak`).
    bool existedBefore = false;///< Tệp chính có tồn tại trước khi giao dịch bắt đầu hay không.
  };

private:
  Vector<ParticipantRecord> participants;
  Stack<std::function<void()>> rollbackCallbacks; ///< Ngăn xếp LIFO chứa callback hoàn nguyên bộ nhớ RAM.
  std::string manifestPath = "";
  bool active = false;
  bool committed = false;

  /// Tìm thư mục gốc quản lý dữ liệu (`data/`, `sandbox*` hoặc thư mục cha) để đặt `.tx_manifest`.
  static std::string findRootDataDir(const std::string &filePath) {
    std::filesystem::path cur =
        std::filesystem::absolute(filePath).parent_path();
    while (cur.has_parent_path()) {
      std::string fname = cur.filename().string();
      if (fname == "data" || fname.find("sandbox") != std::string::npos) {
        return cur.string();
      }
      if (fname == "Device" || fname == "PAY" || fname == "people" ||
          fname == "system") {
        return cur.parent_path().string();
      }
      cur = cur.parent_path();
    }
    return std::filesystem::path(filePath).parent_path().string();
  }

  /// Ghi tệp `.tx_manifest` một cách nguyên tử và ép flush xuống đĩa với trạng thái `status`.
  bool writeManifest(const std::string &status) {
    if (manifestPath.empty())
      return false;
    bool ok = FileHelper::atomicWrite(manifestPath, [&](std::ofstream &out) {
      out << "STATUS=" << status << "\n";
      for (const auto &p : participants) {
        out << "PARTICIPANT|" << p.originalPath << "|" << p.backupPath << "|"
            << (p.existedBefore ? "1" : "0") << "\n";
      }
      return out.good();
    });
    if (!ok) {
      std::cerr << "[FileTransaction Lỗi] Không thể ghi manifest trạng thái '"
                << status << "' tại: " << manifestPath << std::endl;
      return false;
    }
    FileHelper::flushFile(manifestPath);
    return true;
  }

  /// Dọn dẹp toàn bộ tệp snapshot `.tx_bak` và tệp `.tx_manifest` sau khi kết thúc giao dịch.
  void cleanupBackups() {
    std::error_code ec;
    for (const auto &p : participants) {
      if (!p.backupPath.empty()) {
        std::filesystem::remove(p.backupPath, ec);
      }
    }
    if (!manifestPath.empty()) {
      std::filesystem::remove(manifestPath, ec);
    }
  }

public:
  FileTransaction() = default;

  /// Destructor theo mẫu RAII: tự động rollback nếu giao dịch vẫn đang mở khi thoát phạm vi.
  ~FileTransaction() {
    if (active && !committed) {
      rollback();
    }
  }

  /// Đăng ký một tệp dữ liệu tham gia giao dịch (tự loại trùng đường dẫn).
  void addParticipant(const std::string &filePath) {
    if (filePath.empty())
      return;
    for (const auto &p : participants) {
      if (p.originalPath == filePath)
        return;
    }
    ParticipantRecord rec;
    rec.originalPath = filePath;
    rec.backupPath = filePath + ".tx_bak";
    participants.push_back(rec);

    if (manifestPath.empty()) {
      manifestPath = findRootDataDir(filePath) + "/.tx_manifest";
    }
  }

  /// Đăng ký callback hoàn nguyên trạng thái RAM vào Stack (sẽ chạy theo thứ tự LIFO khi rollback).
  void onRollback(std::function<void()> cb) { rollbackCallbacks.push(cb); }

  /**
   * @brief Bắt đầu giao dịch: ghi trạng thái `PREPARING`, tạo snapshot `.tx_bak`
   *        bền vững cho mọi tệp tham gia, rồi chuyển manifest sang `ACTIVE`.
   * @return true nếu toàn bộ snapshot đã sẵn sàng trên đĩa.
   */
  bool begin() {
    if (participants.empty()) {
      active = true;
      committed = false;
      return true;
    }

    if (manifestPath.empty()) {
      manifestPath =
          findRootDataDir(participants[0].originalPath) + "/.tx_manifest";
    }

    std::error_code ec;
    // Bước 1: Kiểm tra sự tồn tại của file gốc
    for (auto &p : participants) {
      p.existedBefore = std::filesystem::exists(p.originalPath, ec);
    }

    // Bước 2: Ghi manifest với trạng thái PREPARING
    if (!writeManifest("PREPARING")) {
      cleanupBackups();
      return false;
    }

    // Bước 3: Tạo bản sao lưu an toàn bền vững (.tx_bak)
    for (const auto &p : participants) {
      if (p.existedBefore) {
        std::string tmpBak = p.backupPath + ".tmp";
        std::filesystem::copy_file(
            p.originalPath, tmpBak,
            std::filesystem::copy_options::overwrite_existing, ec);
        if (ec) {
          std::cerr << "[FileTransaction Lỗi] Không thể copy snapshot tạm: "
                    << tmpBak << " (" << ec.message() << ")" << std::endl;
          cleanupBackups();
          return false;
        }
        FileHelper::flushFile(tmpBak);
#ifdef _WIN32
        if (!MoveFileExA(tmpBak.c_str(), p.backupPath.c_str(),
                         MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
          std::filesystem::remove(tmpBak, ec);
          cleanupBackups();
          return false;
        }
#else
        std::filesystem::rename(tmpBak, p.backupPath, ec);
        if (ec) {
          std::filesystem::remove(tmpBak, ec);
          cleanupBackups();
          return false;
        }
#endif
      }
    }

    // Bước 4: Toàn bộ snapshot đã hoàn tất bền vững trên đĩa -> Cập nhật
    // manifest sang ACTIVE
    if (!writeManifest("ACTIVE")) {
      cleanupBackups();
      return false;
    }
    active = true;
    committed = false;
    return true;
  }

  /**
   * @brief Xác nhận giao dịch thành công: ghi Commit Marker `COMMITTED` xuống đĩa
   *        trước khi xóa các bản sao lưu để bảo vệ trước sự cố mất điện giữa chừng.
   */
  bool commit() {
    if (!active || committed)
      return false;

    // Điểm commit quan trọng: Ghi commit marker xuống đĩa trước khi xóa backups
    if (!writeManifest("COMMITTED")) {
      return false;
    }

    // Giờ mới an toàn xóa bỏ các file snapshot
    cleanupBackups();
    committed = true;
    active = false;
    return true;
  }

  /**
   * @brief Hoàn nguyên giao dịch khi thất bại hoặc hủy giữa chừng.
   *
   * Khôi phục từng tệp gốc từ snapshot `.tx_bak` (hoặc xóa tệp mới tạo trong giao dịch),
   * giữ lại manifest/snapshot nếu có lỗi I/O để lần khởi động sau tiếp tục khôi phục,
   * sau đó thực thi các callback hoàn nguyên RAM theo thứ tự LIFO từ `Stack`.
   */
  void rollback() {
    if (!active || committed)
      return;

    bool allRestored = true;
    std::error_code ec;
    for (const auto &p : participants) {
      if (p.existedBefore) {
        if (std::filesystem::exists(p.backupPath, ec)) {
          // Khôi phục file chính từ backup
          bool ok =
              FileHelper::atomicWrite(p.originalPath, [&](std::ofstream &out) {
                std::ifstream in(p.backupPath, std::ios::binary);
                if (!in.is_open())
                  return false;
                out << in.rdbuf();
                return in.good() || in.eof();
              });
          if (!ok) {
            allRestored = false;
            std::cerr << "[FileTransaction Lỗi Rollback] Không thể khôi phục "
                      << p.originalPath << " từ " << p.backupPath << std::endl;
          }
        } else {
          allRestored = false;
          std::cerr << "[FileTransaction Lỗi Rollback] Thiếu snapshot backup: "
                    << p.backupPath << std::endl;
        }
      } else {
        // Trước giao dịch file này chưa tồn tại, nếu đã được tạo trong giao
        // dịch dở dang thì xóa đi
        if (std::filesystem::exists(p.originalPath, ec)) {
          std::filesystem::remove(p.originalPath, ec);
          if (ec) {
            allRestored = false;
            std::cerr
                << "[FileTransaction Lỗi Rollback] Không thể xóa file mới tạo: "
                << p.originalPath << " (" << ec.message() << ")" << std::endl;
          }
        }
      }
    }
    if (allRestored) {
      cleanupBackups();
    } else {
      std::cerr << "[FileTransaction Cảnh báo Rollback] Giữ lại "
                   "manifest/snapshot để khôi phục lại lần sau."
                << std::endl;
    }

    // Thực thi các callback rollback RAM theo thứ tự ngược lại (LIFO)
    while (!rollbackCallbacks.isEmpty()) {
      std::function<void()> cb = std::move(rollbackCallbacks.top());
      rollbackCallbacks.pop();
      try {
        cb();
      } catch (const std::exception &e) {
        std::cerr << "[FileTransaction Ngoại lệ Rollback] " << e.what()
                  << std::endl;
      } catch (...) {
        std::cerr << "[FileTransaction Ngoại lệ Rollback không xác định]"
                  << std::endl;
      }
    }

    active = false;
  }

  bool isActive() const { return active; }
  bool isCommitted() const { return committed; }

  /**
   * @brief Quét thư mục dữ liệu khi khởi động để khôi phục các giao dịch bị ngắt đột ngột.
   *
   * Xử lý đầy đủ 3 kịch bản Crash Recovery dựa trên trạng thái trong `.tx_manifest`
   * (`COMMITTED`, `ACTIVE`, `PREPARING`) và dọn các tệp `.tx_bak` mồ côi khi an toàn.
   */
  static void recoverPendingTransactions(const std::string &searchDirectory) {
    std::error_code ec;
    if (!std::filesystem::exists(searchDirectory, ec))
      return;

    // 1. Quét tìm tất cả các file .tx_manifest
    Vector<std::string> manifestFiles;
    std::string rootManifest = searchDirectory + "/.tx_manifest";
    if (std::filesystem::exists(rootManifest, ec)) {
      manifestFiles.push_back(rootManifest);
    }

    for (const auto &entry :
         std::filesystem::recursive_directory_iterator(searchDirectory, ec)) {
      if (entry.is_regular_file()) {
        std::string fname = entry.path().filename().string();
        if (fname == ".tx_manifest") {
          std::string p = entry.path().string();
          bool found = false;
          for (const auto &m : manifestFiles) {
            if (m == p) {
              found = true;
              break;
            }
          }
          if (!found)
            manifestFiles.push_back(p);
        }
      }
    }

    // Xử lý từng manifest tìm thấy
    bool anyManifestKept = false;
    for (const auto &mPath : manifestFiles) {
      std::ifstream in(mPath);
      if (!in.is_open())
        continue;

      std::string line;
      std::string status = "UNKNOWN";
      Vector<ParticipantRecord> records;
      bool firstLine = true;

      while (std::getline(in, line)) {
        if (firstLine) {
          StringHelper::stripUtf8Bom(line);
          firstLine = false;
        }
        if (line.rfind("STATUS=", 0) == 0) {
          status = line.substr(7);
          while (!status.empty() &&
                 (status.back() == '\r' || status.back() == '\n' ||
                  status.back() == ' ')) {
            status.pop_back();
          }
        } else if (line.rfind("PARTICIPANT|", 0) == 0) {
          std::stringstream ss(line);
          std::string token;
          Vector<std::string> parts;
          while (std::getline(ss, token, '|')) {
            parts.push_back(token);
          }
          if (parts.size() >= 4) {
            ParticipantRecord r;
            r.originalPath = parts[1];
            r.backupPath = parts[2];
            r.existedBefore = (parts[3] == "1");
            records.push_back(r);
          }
        }
      }
      in.close();

      if (status == "COMMITTED") {
        // TRƯỜNG HỢP 1: Giao dịch ĐÃ COMMIT trước khi crash!
        // TUYỆT ĐỐI KHÔNG ROLLBACK đè lên dữ liệu mới! Chỉ xóa backup dở dang
        std::cout
            << "[Crash Recovery] Phát hiện giao dịch đã COMMITTED trước sự cố. "
            << "Bảo toàn dữ liệu đã commit, chỉ dọn dẹp các snapshot thừa."
            << std::endl;
        for (const auto &r : records) {
          std::filesystem::remove(r.backupPath, ec);
        }
        std::filesystem::remove(mPath, ec);
      } else if (status == "ACTIVE") {
        // TRƯỜNG HỢP 2: Giao dịch bị crash dở dang chưa commit -> Bắt buộc
        // ROLLBACK
        std::cout << "[Crash Recovery] Phát hiện giao dịch dở dang (ACTIVE). "
                  << "Đang rollback toàn bộ file về trạng thái an toàn trước "
                     "giao dịch..."
                  << std::endl;
        bool allRestored = true;
        for (const auto &r : records) {
          if (r.existedBefore) {
            if (std::filesystem::exists(r.backupPath, ec)) {
              bool ok = FileHelper::atomicWrite(
                  r.originalPath, [&](std::ofstream &out) {
                    std::ifstream bin(r.backupPath, std::ios::binary);
                    if (!bin.is_open())
                      return false;
                    out << bin.rdbuf();
                    return bin.good() || bin.eof();
                  });
              if (ok) {
                std::filesystem::remove(r.backupPath, ec);
              } else {
                allRestored = false;
                std::cerr << "[Crash Recovery Lỗi] Không thể khôi phục "
                          << r.originalPath << " từ " << r.backupPath
                          << std::endl;
              }
            } else {
              allRestored = false;
              std::cerr << "[Crash Recovery Lỗi] Thiếu snapshot backup: "
                        << r.backupPath << std::endl;
            }
          } else {
            if (std::filesystem::exists(r.originalPath, ec)) {
              std::filesystem::remove(r.originalPath, ec);
              if (ec)
                allRestored = false;
            }
            std::filesystem::remove(r.backupPath, ec);
          }
        }
        if (allRestored) {
          std::filesystem::remove(mPath, ec);
        } else {
          anyManifestKept = true;
        }
      } else if (status == "PREPARING") {
        // TRƯỜNG HỢP 3: Crash trong lúc đang tạo snapshot -> Bản backup có thể
        // không hoàn chỉnh, nhưng file gốc CHƯA HỀ bị sửa đổi gì! TUYỆT ĐỐI
        // KHÔNG RESTORE từ snapshot hỏng!
        std::cout
            << "[Crash Recovery] Giao dịch bị ngắt khi đang tạo snapshot "
               "(PREPARING). "
            << "Dữ liệu gốc hoàn toàn an toàn, đang dọn dẹp snapshot dở dang."
            << std::endl;
        for (const auto &r : records) {
          std::filesystem::remove(r.backupPath, ec);
          std::filesystem::remove(r.backupPath + ".tmp", ec);
        }
        std::filesystem::remove(mPath, ec);
      }
    }

    // 2. Dọn dẹp bất kỳ file .tx_bak mồ côi nào không có manifest (tránh rác đĩa)
    // Chỉ dọn khi không có manifest nào bị giữ lại do lỗi khôi phục.
    if (anyManifestKept) {
      return;
    }
    for (const auto &entry :
         std::filesystem::recursive_directory_iterator(searchDirectory, ec)) {
      if (entry.is_regular_file()) {
        std::string pathStr = entry.path().string();
        if (pathStr.size() > 7 &&
            pathStr.substr(pathStr.size() - 7) == ".tx_bak") {
          std::filesystem::remove(pathStr, ec);
        }
        if (pathStr.size() > 11 &&
            pathStr.substr(pathStr.size() - 11) == ".tx_bak.tmp") {
          std::filesystem::remove(pathStr, ec);
        }
      }
    }
  }
};

#endif // TRANSACTION_COORDINATOR_H
