#ifndef APPLOCK_H
#define APPLOCK_H

#include <string>
#include <iostream>
#include <fstream>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <unistd.h>
#include <fcntl.h>
#include <sys/file.h>
#include <errno.h>
#include <cstring>
#endif

/**
 * @file AppLock.h
 * @brief Hạ tầng khóa ứng dụng đơn phiên bản (Single-Instance OS Lock + RAII).
 *
 * Ngăn chặn hai hoặc nhiều tiến trình chạy đồng thời cùng ghi vào thư mục `data/`,
 * loại bỏ nguy cơ tranh chấp ghi đè (race condition) và hỏng dữ liệu tệp phẳng.
 *
 * Cơ chế bảo vệ đa nền tảng:
 *  - Windows: Mở tệp khóa bằng `CreateFileA` với `dwShareMode = 0` (khóa độc quyền cấp OS).
 *  - Linux/POSIX: Khóa không chặn bằng `flock(fd, LOCK_EX | LOCK_NB)`.
 *  - RAII & an toàn khi crash: Khóa tự động giải phóng trong destructor `~AppLock()`, đồng thời
 *    hệ điều hành tự động thu hồi handle/file descriptor nếu tiến trình dừng đột ngột.
 */
class AppLock {
private:
    std::string lockFilePath;
    bool locked;

#if defined(_WIN32)
    HANDLE fileHandle;
#else
    int fd;
#endif

public:
    // Khởi tạo đối tượng quản lý khóa tại đường dẫn `path` (chưa chiếm khóa cho tới khi gọi acquire)
    explicit AppLock(const std::string& path)
        : lockFilePath(path),
          locked(false)
#if defined(_WIN32)
        , fileHandle(INVALID_HANDLE_VALUE)
#else
        , fd(-1)
#endif
    {}

    // Destructor theo chuẩn RAII: tự động nhả khóa và dọn tệp khóa khi đối tượng ra khỏi phạm vi
    ~AppLock() {
        release();
    }

    // Cấm sao chép để bảo đảm quyền sở hữu duy nhất đối với handle/fd khóa OS
    AppLock(const AppLock&) = delete;
    AppLock& operator=(const AppLock&) = delete;

    // Hỗ trợ chuyển quyền sở hữu (move semantics) an toàn, vô hiệu hóa đối tượng nguồn
    AppLock(AppLock&& other) noexcept
        : lockFilePath(std::move(other.lockFilePath)),
          locked(other.locked)
#if defined(_WIN32)
        , fileHandle(other.fileHandle)
#else
        , fd(other.fd)
#endif
    {
        other.locked = false;
#if defined(_WIN32)
        other.fileHandle = INVALID_HANDLE_VALUE;
#else
        other.fd = -1;
#endif
    }

    AppLock& operator=(AppLock&& other) noexcept {
        if (this != &other) {
            release();
            lockFilePath = std::move(other.lockFilePath);
            locked = other.locked;
#if defined(_WIN32)
            fileHandle = other.fileHandle;
            other.fileHandle = INVALID_HANDLE_VALUE;
#else
            fd = other.fd;
            other.fd = -1;
#endif
            other.locked = false;
        }
        return *this;
    }

    bool isLocked() const {
        return locked;
    }

    const std::string& getLockFilePath() const {
        return lockFilePath;
    }

    /**
     * @brief Chiếm khóa độc quyền cấp hệ điều hành và ghi PID tiến trình hiện tại vào tệp khóa.
     * @param outErrorMessage Nhận thông báo lỗi chi tiết nếu khóa đang bị tiến trình khác giữ hoặc lỗi I/O.
     * @return true nếu chiếm khóa thành công (hoặc đã giữ khóa trước đó), false nếu thất bại.
     */
    bool acquire(std::string& outErrorMessage) {
        if (locked) return true;

#if defined(_WIN32)
        // Mở hoặc tạo file lock với dwShareMode = 0 (không chia sẻ quyền đọc/ghi cho tiến trình khác)
        fileHandle = CreateFileA(
            lockFilePath.c_str(),
            GENERIC_READ | GENERIC_WRITE,
            0, // Exclusive access
            NULL,
            OPEN_ALWAYS,
            FILE_ATTRIBUTE_NORMAL,
            NULL
        );

        if (fileHandle == INVALID_HANDLE_VALUE) {
            DWORD err = GetLastError();
            if (err == ERROR_SHARING_VIOLATION || err == ERROR_ACCESS_DENIED) {
                outErrorMessage = "Ung dung PBL2 dang chay o mot tien trinh khac (file lock: " + lockFilePath + ").";
            } else {
                outErrorMessage = "Khong the tao file lock tai: " + lockFilePath + " (ma loi: " + std::to_string(err) + ").";
            }
            return false;
        }

        // Ghi PID hiện tại vào file để dễ chẩn đoán tiến trình nào đang giữ lock
        DWORD pid = GetCurrentProcessId();
        std::string pidStr = std::to_string(pid) + "\n";
        DWORD written = 0;
        SetFilePointer(fileHandle, 0, NULL, FILE_BEGIN);
        SetEndOfFile(fileHandle);
        WriteFile(fileHandle, pidStr.data(), static_cast<DWORD>(pidStr.size()), &written, NULL);
        FlushFileBuffers(fileHandle);

        locked = true;
        return true;
#else
        fd = open(lockFilePath.c_str(), O_RDWR | O_CREAT, 0666);
        if (fd < 0) {
            outErrorMessage = "Khong the tao file lock: " + lockFilePath + " (" + strerror(errno) + ").";
            return false;
        }

        if (flock(fd, LOCK_EX | LOCK_NB) != 0) {
            if (errno == EWOULDBLOCK || errno == EAGAIN) {
                outErrorMessage = "Ung dung PBL2 dang chay o mot tien trinh khac (file lock: " + lockFilePath + ").";
            } else {
                outErrorMessage = "Loi khoa file lock: " + std::string(strerror(errno));
            }
            close(fd);
            fd = -1;
            return false;
        }

        pid_t pid = getpid();
        std::string pidStr = std::to_string(pid) + "\n";
        ftruncate(fd, 0);
        lseek(fd, 0, SEEK_SET);
        write(fd, pidStr.data(), pidStr.size());
        fsync(fd);

        locked = true;
        return true;
#endif
    }

    // Nạp chồng rút gọn của acquire() khi không cần lấy chuỗi thông báo lỗi
    bool acquire() {
        std::string err;
        return acquire(err);
    }

    // Giải phóng khóa OS (CloseHandle / flock LOCK_UN + close) và xóa tệp khóa khi thoát bình thường
    void release() {
        if (!locked) return;

#if defined(_WIN32)
        if (fileHandle != INVALID_HANDLE_VALUE) {
            CloseHandle(fileHandle);
            fileHandle = INVALID_HANDLE_VALUE;
            // Xóa file lock khi thoát bình thường
            DeleteFileA(lockFilePath.c_str());
        }
#else
        if (fd >= 0) {
            flock(fd, LOCK_UN);
            close(fd);
            fd = -1;
            unlink(lockFilePath.c_str());
        }
#endif
        locked = false;
    }
};

#endif // APPLOCK_H
