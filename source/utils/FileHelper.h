#ifndef FILEHELPER_H
#define FILEHELPER_H

#include <string>
#include <fstream>
#include <iostream>
#include <filesystem>
#include <functional>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <fcntl.h>
#endif

/**
 * @file FileHelper.h
 * @brief Hạ tầng ghi tệp nguyên tử (Atomic File Write), đẩy đĩa vật lý (Durable Flush)
 *        và mô phỏng lỗi ghi đĩa (Failure Injection) cho toàn bộ hệ thống lưu trữ tệp phẳng.
 *
 * Cơ chế bảo vệ dữ liệu:
 *  1. Ghi toàn bộ nội dung vào tệp tạm (`<target>.tmp`) ở chế độ nhị phân trước; tuyệt đối không
 *     truncate trực tiếp tệp đích nên dữ liệu gốc vẫn nguyên vẹn nếu xảy ra lỗi giữa chừng.
 *  2. Kiểm tra tính toàn vẹn của luồng ghi và đẩy cưỡng bức bộ đệm hệ điều hành xuống đĩa vật lý
 *     (`FlushFileBuffers` trên Windows / `fsync` trên POSIX) trước khi thay thế.
 *  3. Thay thế nguyên tử tệp đích: trên Windows dùng `MoveFileExA` kèm `MOVEFILE_REPLACE_EXISTING |
 *     MOVEFILE_WRITE_THROUGH` kết hợp vòng lặp retry (12 lần x 25ms) để vượt qua khóa tạm thời của
 *     phần mềm diệt virus/Windows Search Indexer; trên POSIX dùng `std::filesystem::rename`.
 *  4. Hỗ trợ Failure Injection (`simulateFailureOn`) để kiểm thử tự động cơ chế Transaction & Rollback.
 */
class FileHelper {
private:
    inline static std::string s_failureInjectionPath = "";

public:
    // Kích hoạt mô phỏng lỗi ghi đĩa có chủ đích trên mọi đường dẫn chứa `pathSubstring` (phục vụ unit test)
    static void simulateFailureOn(const std::string& pathSubstring) {
        s_failureInjectionPath = pathSubstring;
    }

    // Tắt chế độ mô phỏng lỗi ghi đĩa
    static void clearSimulatedFailure() {
        s_failureInjectionPath = "";
    }

    // Kiểm tra đường dẫn `path` có nằm trong phạm vi mô phỏng lỗi ghi đĩa hay không
    static bool isSimulatedFailure(const std::string& path) {
        if (s_failureInjectionPath.empty()) return false;
        return path.find(s_failureInjectionPath) != std::string::npos;
    }

    /**
     * @brief Đẩy cưỡng bức toàn bộ buffer của hệ điều hành xuống thiết bị lưu trữ vật lý (Durable Flush):
     *        dùng `FlushFileBuffers` trên Windows và `fsync` trên Linux/POSIX.
     */
    static void flushFile(const std::string& path) {
#ifdef _WIN32
        HANDLE hFile = CreateFileA(path.c_str(), GENERIC_READ | GENERIC_WRITE,
                                   FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                                   OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (hFile != INVALID_HANDLE_VALUE) {
            FlushFileBuffers(hFile);
            CloseHandle(hFile);
        }
#else
        int fd = open(path.c_str(), O_RDWR);
        if (fd >= 0) {
            fsync(fd);
            close(fd);
        }
#endif
    }

    /**
     * @brief Ghi dữ liệu nguyên tử qua callback theo quy trình 4 bước:
     *        tạo `.tmp` nhị phân -> ghi & kiểm tra stream -> `flushFile()` -> đổi tên nguyên tử sang `targetPath`.
     * @param targetPath Đường dẫn tệp đích cần cập nhật.
     * @param writeCallback Hàm/lambda nhận `std::ofstream&`, trả về `true` nếu toàn bộ dữ liệu hợp lệ.
     * @return true nếu ghi, đồng bộ vật lý và thay thế tệp đích thành công; false nếu thất bại (tệp gốc được bảo toàn).
     */
    template <typename WriteCallback>
    static bool atomicWrite(const std::string& targetPath, WriteCallback writeCallback) {
        // Kiểm tra mô phỏng lỗi kiểm thử
        if (isSimulatedFailure(targetPath)) {
            std::cerr << "[FileHelper Cảnh báo Test] Đã mô phỏng lỗi ghi đĩa có chủ đích trên file: "
                      << targetPath << std::endl;
            return false;
        }

        std::error_code ec;
        std::filesystem::path p(targetPath);
        std::filesystem::path parent = p.parent_path();
        if (!parent.empty() && !std::filesystem::exists(parent, ec)) {
            std::filesystem::create_directories(parent, ec);
            if (ec) {
                std::cerr << "[FileHelper Lỗi] Không thể tạo thư mục cha: " << parent.string()
                          << " (" << ec.message() << ")" << std::endl;
                return false;
            }
        }

        std::string tmpPath = targetPath + ".tmp";

        // 1. Mở file tạm với cờ binary truncate (tránh chuyển đổi LF -> CRLF gây \r\r\n khi rollback nhị phân)
        std::ofstream tmpFile(tmpPath, std::ios::out | std::ios::trunc | std::ios::binary);
        if (!tmpFile.is_open()) {
            std::cerr << "[FileHelper Lỗi] Không thể mở file tạm để ghi: " << tmpPath << std::endl;
            return false;
        }

        // 2. Thực thi ghi dữ liệu
        bool writeSuccess = false;
        try {
            writeSuccess = writeCallback(tmpFile);
        } catch (const std::exception& e) {
            std::cerr << "[FileHelper Ngoại lệ] Lỗi trong callback ghi file: " << e.what() << std::endl;
            writeSuccess = false;
        } catch (...) {
            std::cerr << "[FileHelper Ngoại lệ] Lỗi không xác định trong callback ghi file." << std::endl;
            writeSuccess = false;
        }

        // 3. Kiểm tra tính toàn vẹn của stream trước khi flush/close
        if (!writeSuccess || tmpFile.fail() || !tmpFile.good()) {
            tmpFile.close();
            std::filesystem::remove(tmpPath, ec);
            std::cerr << "[FileHelper Lỗi] Dữ liệu ghi không hợp lệ hoặc stream bị lỗi: " << tmpPath << std::endl;
            return false;
        }

        tmpFile.flush();
        tmpFile.close();

        // 3.5. Đẩy cưỡng bức toàn bộ buffer hệ điều hành xuống thiết bị lưu trữ vật lý (Physical Flush)
        flushFile(tmpPath);

        // 4. Thay thế nguyên tử tệp đích bằng tệp tạm (Windows retry chống khóa tạm của AV/Indexer)
#ifdef _WIN32
        bool replaced = false;
        DWORD winErr = 0;
        for (int retry = 0; retry < 12; ++retry) {
            SetFileAttributesA(targetPath.c_str(), FILE_ATTRIBUTE_NORMAL);
            if (MoveFileExA(tmpPath.c_str(), targetPath.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
                replaced = true;
                break;
            }
            winErr = GetLastError();
            Sleep(25);
        }
        if (!replaced) {
            std::filesystem::remove(tmpPath, ec);
            std::cerr << "[FileHelper Lỗi] MoveFileExA thất bại với mã lỗi Windows: " << winErr
                      << " cho file " << targetPath << " (dữ liệu gốc được bảo toàn)." << std::endl;
            return false;
        }
#else
        std::filesystem::rename(tmpPath, targetPath, ec);
        if (ec) {
            std::filesystem::remove(tmpPath, ec);
            std::cerr << "[FileHelper Lỗi] std::filesystem::rename thất bại: " << ec.message() << std::endl;
            return false;
        }
#endif

        return true;
    }

    /**
     * @brief Khởi tạo tệp rỗng kèm dòng header chuẩn bằng ghi nguyên tử nếu tệp chưa tồn tại (không ghi đè tệp sẵn có).
     */
    static bool createEmptyFileWithHeader(const std::string& targetPath, const std::string& headerLine) {
        std::error_code ec;
        if (std::filesystem::exists(targetPath, ec)) {
            return true; // File đã tồn tại, không ghi đè
        }
        return atomicWrite(targetPath, [&](std::ofstream& file) {
            file << headerLine << "\n";
            return true;
        });
    }
};

#endif // FILEHELPER_H

