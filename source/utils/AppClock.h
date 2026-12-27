#ifndef APP_CLOCK_H
#define APP_CLOCK_H

#include "DateTime.h"
#include "FileHelper.h"
#include "PathHelper.h"
#include "StringHelper.h"
#include <ctime>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>

/**
 * @file AppClock.h
 * @brief Hạ tầng đồng hồ mô phỏng thống nhất (Meyer's Singleton) cho toàn hệ thống (Core + UI).
 *
 * Cơ chế kỹ thuật & bảo vệ dữ liệu:
 *  - Áp dụng Meyer's Singleton (`AppClock::instance()`) bảo đảm chỉ có một nguồn thời gian
 *    duy nhất trên toàn bộ tầng nghiệp vụ và giao diện (kiểm thử hạn bảo hành, voucher, báo cáo).
 *  - Lưu trữ bền vững tại `data/realTime.txt` theo chuẩn `"DD/MM/YYYY HH:MM:SS"` bằng ghi nguyên tử
 *    (`FileHelper::atomicWrite`); hỗ trợ đọc tương thích ngược `"YYYY-MM-DD HH:MM:SS"` / `"YYYY-MM-DD"`.
 *  - Tự động đồng bộ lại khi `PathHelper::getDataRoot()` thay đổi và hoàn tác (rollback) giá trị
 *    trong RAM nếu thao tác ghi đĩa thất bại.
 */
class AppClock {
private:
    std::string currentSimulatedTime;
    std::string loadedDataRoot;

    // Trả về đường dẫn tuyệt đối/đã phân giải tới tệp lưu thời gian mô phỏng
    std::string getFilePath() const {
        return PathHelper::resolveDataPath("data/realTime.txt");
    }

    // Tự động nạp lại thời gian khi chưa khởi tạo hoặc thư mục gốc dữ liệu (dataRoot) thay đổi
    void ensureLoaded() {
        const std::string curRoot = PathHelper::getDataRoot();
        if (currentSimulatedTime.empty() || loadedDataRoot != curRoot) {
            loadFromFile();
        }
    }

    // Hàm tạo riêng tư của Singleton: nạp mốc thời gian từ đĩa hoặc dùng mốc mặc định
    AppClock() {
        loadFromFile();
        if (currentSimulatedTime.empty()) {
            currentSimulatedTime = "17/10/2026 12:00:00";
        }
    }

public:
    // Trả về thể hiện duy nhất của đồng hồ mô phỏng theo chuẩn Meyer's Singleton (an toàn khởi tạo tĩnh C++11+)
    static AppClock& instance() {
        static AppClock inst;
        return inst;
    }

    // Nạp mốc thời gian mô phỏng từ `data/realTime.txt`, tự loại bỏ UTF-8 BOM và chuẩn hóa định dạng
    void loadFromFile() {
        loadedDataRoot = PathHelper::getDataRoot();
        std::ifstream file(getFilePath());
        if (file.is_open()) {
            std::string line;
            if (std::getline(file, line)) {
                StringHelper::stripUtf8Bom(line);
                line = StringHelper::trim(line);
                DateTime dt(0, 0, 0, 0, 0, 0);
                if (DateTime::tryParse(line, dt)) {
                    currentSimulatedTime = dt.toString();
                    file.close();
                    return;
                }
            }
            file.close();
        }
        currentSimulatedTime = "17/10/2026 12:00:00";
    }

    // Lưu mốc thời gian hiện tại xuống đĩa bằng ghi nguyên tử (Atomic Write)
    bool saveToFile() {
        return FileHelper::atomicWrite(getFilePath(), [&](std::ofstream& file) {
            file << currentSimulatedTime << "\n";
            return file.good();
        });
    }

    // Lấy chuỗi ngày giờ mô phỏng hiện tại ("DD/MM/YYYY HH:MM:SS")
    std::string getCurrentDateTime() {
        ensureLoaded();
        return currentSimulatedTime;
    }

    // Lấy phần ngày mô phỏng hiện tại ("DD/MM/YYYY")
    std::string getCurrentDate() {
        ensureLoaded();
        DateTime dt(0, 0, 0, 0, 0, 0);
        if (DateTime::tryParse(currentSimulatedTime, dt)) {
            return dt.toDateString();
        }
        if (currentSimulatedTime.length() >= 10) {
            return currentSimulatedTime.substr(0, 10);
        }
        return "17/10/2026";
    }

    // Trả về đối tượng DateTime tương ứng với thời điểm mô phỏng hiện tại
    DateTime getCurrentDateTimeObj() {
        ensureLoaded();
        DateTime dt(2026, 10, 17, 12, 0, 0);
        DateTime::tryParse(currentSimulatedTime, dt);
        return dt;
    }

    // Quy đổi thời điểm mô phỏng sang Unix timestamp (giây), dự phòng bằng giờ hệ thống nếu không hợp lệ
    std::time_t getSimulationTime() {
        ensureLoaded();
        long long sec = dateTimeToEpochSeconds(currentSimulatedTime);
        return (sec > 0) ? static_cast<std::time_t>(sec) : std::time(nullptr);
    }

    // Lấy năm hiện tại theo đồng hồ mô phỏng
    int getCurrentYear() {
        return getCurrentDateTimeObj().year;
    }

    // Tịnh tiến đồng hồ mô phỏng trong RAM thêm `seconds` giây (dùng localtime_s/localtime_r an toàn luồng)
    void advanceSeconds(int seconds = 1) {
        ensureLoaded();
        DateTime dt(0, 0, 0, 0, 0, 0);
        if (!DateTime::tryParse(currentSimulatedTime, dt)) {
            dt = DateTime(2026, 10, 17, 12, 0, 0);
        }
        std::tm tmTime = {};
        tmTime.tm_year = dt.year - 1900;
        tmTime.tm_mon = dt.month - 1;
        tmTime.tm_mday = dt.day;
        tmTime.tm_hour = dt.hour;
        tmTime.tm_min = dt.minute;
        tmTime.tm_sec = dt.second + seconds;
        tmTime.tm_isdst = -1;

        std::time_t nextTime = std::mktime(&tmTime);
        if (nextTime != (std::time_t)(-1)) {
            std::tm nextTm;
#ifdef _WIN32
            localtime_s(&nextTm, &nextTime);
#else
            localtime_r(&nextTime, &nextTm);
#endif
            DateTime nextDt(nextTm.tm_year + 1900, nextTm.tm_mon + 1, nextTm.tm_mday,
                            nextTm.tm_hour, nextTm.tm_min, nextTm.tm_sec);
            currentSimulatedTime = nextDt.toString();
        }
    }

    // Thiết lập mốc thời gian mô phỏng mới và ghi xuống đĩa; hoàn tác RAM nếu ghi thất bại
    bool setDateTime(const std::string& dtStr) {
        ensureLoaded();
        DateTime dt(0, 0, 0, 0, 0, 0);
        if (!DateTime::tryParse(dtStr, dt)) {
            return false;
        }
        std::string previous = currentSimulatedTime;
        currentSimulatedTime = dt.toString();
        if (!saveToFile()) {
            currentSimulatedTime = previous;
            return false;
        }
        return true;
    }

    // Đồng bộ đồng hồ mô phỏng về thời gian thực của hệ điều hành; hoàn tác RAM nếu lưu đĩa thất bại
    bool resetToSystemNow() {
        ensureLoaded();
        std::string previous = currentSimulatedTime;
        currentSimulatedTime = DateTime::now().toString();
        if (!saveToFile()) {
            currentSimulatedTime = previous;
            return false;
        }
        return true;
    }

    // Tua nhanh (hoặc lùi) đồng hồ mô phỏng theo số ngày và ghi bền vững xuống đĩa; hoàn tác RAM nếu lỗi ghi
    bool advanceDays(int days) {
        ensureLoaded();
        DateTime dt(0, 0, 0, 0, 0, 0);
        if (!DateTime::tryParse(currentSimulatedTime, dt)) {
            dt = DateTime(2026, 10, 17, 12, 0, 0);
        }
        std::tm tmTime = {};
        tmTime.tm_year = dt.year - 1900;
        tmTime.tm_mon = dt.month - 1;
        tmTime.tm_mday = dt.day + days;
        tmTime.tm_hour = dt.hour;
        tmTime.tm_min = dt.minute;
        tmTime.tm_sec = dt.second;
        tmTime.tm_isdst = -1;

        std::time_t nextTime = std::mktime(&tmTime);
        if (nextTime == (std::time_t)(-1)) {
            return false;
        }
        std::tm nextTm;
#ifdef _WIN32
        localtime_s(&nextTm, &nextTime);
#else
        localtime_r(&nextTime, &nextTm);
#endif
        DateTime nextDt(nextTm.tm_year + 1900, nextTm.tm_mon + 1, nextTm.tm_mday,
                        nextTm.tm_hour, nextTm.tm_min, nextTm.tm_sec);
        std::string previous = currentSimulatedTime;
        currentSimulatedTime = nextDt.toString();
        if (!saveToFile()) {
            currentSimulatedTime = previous;
            return false;
        }
        return true;
    }

    // Kiểm tra ngày hết hạn (voucher, bảo hành) đã quá hạn so với ngày mô phỏng hiện tại chưa
    bool isDateExpired(const std::string& expiryDate) {
        if (expiryDate.empty()) return false;
        long long expDays = dateToEpochDays(expiryDate);
        long long currentDays = dateToEpochDays(getCurrentDate());
        if (expDays == 0 || currentDays == 0) return false;
        return currentDays > expDays;
    }

    // Tính số ngày còn lại tính đến ngày hết hạn (giá trị âm biểu thị đã quá hạn)
    int getRemainingDays(const std::string& expiryDate) {
        if (expiryDate.empty()) return 0;
        long long expDays = dateToEpochDays(expiryDate);
        long long currentDays = dateToEpochDays(getCurrentDate());
        return static_cast<int>(expDays - currentDays);
    }

    // Hàm tiện ích tĩnh lấy nhanh đối tượng DateTime mô phỏng hiện tại
    static DateTime now() {
        return instance().getCurrentDateTimeObj();
    }

    // Sinh khóa ngày dạng "DDMMYYYY" phục vụ sinh mã chứng từ theo ngày (IdGenerator)
    static std::string currentDateKey() {
        const DateTime dt = now();
        std::ostringstream oss;
        oss << std::setfill('0') << std::setw(2) << dt.day
            << std::setw(2) << dt.month
            << std::setw(4) << dt.year;
        return oss.str();
    }

    // Quy đổi chuỗi ngày sang số ngày kể từ Unix epoch để so sánh/trừ khoảng ngày
    static long long dateToEpochDays(const std::string& dateStr) {
        DateTime dt(0, 0, 0, 0, 0, 0);
        if (!DateTime::tryParse(dateStr, dt)) {
            return 0;
        }
        std::tm tmDate = {};
        tmDate.tm_year = dt.year - 1900;
        tmDate.tm_mon = dt.month - 1;
        tmDate.tm_mday = dt.day;
        tmDate.tm_hour = 0;
        tmDate.tm_min = 0;
        tmDate.tm_sec = 0;
        tmDate.tm_isdst = -1;
        std::time_t t = std::mktime(&tmDate);
        if (t == (std::time_t)-1) return 0;
        return static_cast<long long>(t) / 86400;
    }

    // Quy đổi chuỗi ngày giờ sang số giây kể từ Unix epoch
    static long long dateTimeToEpochSeconds(const std::string& timeStr) {
        DateTime dt(0, 0, 0, 0, 0, 0);
        if (!DateTime::tryParse(timeStr, dt)) {
            return 0;
        }
        std::tm tmVal = {};
        tmVal.tm_year = dt.year - 1900;
        tmVal.tm_mon = dt.month - 1;
        tmVal.tm_mday = dt.day;
        tmVal.tm_hour = dt.hour;
        tmVal.tm_min = dt.minute;
        tmVal.tm_sec = dt.second;
        tmVal.tm_isdst = -1;
        std::time_t t = std::mktime(&tmVal);
        return (t != (std::time_t)-1) ? static_cast<long long>(t) : 0;
    }

    // Kiểm tra thời điểm `targetTime` có nằm trong đoạn [fromDate 00:00:00, toDate 23:59:59] không
    static bool isDateInRange(const std::string& targetTime,
                              const std::string& fromDate,
                              const std::string& toDate) {
        long long t = dateTimeToEpochSeconds(targetTime);
        if (!fromDate.empty()) {
            long long f = dateTimeToEpochSeconds(fromDate);
            if (f > 0 && t < f) return false;
        }
        if (!toDate.empty()) {
            long long to = dateTimeToEpochSeconds(toDate) + 86399;
            if (to > 86399 && t > to) return false;
        }
        return true;
    }
};

#endif // APP_CLOCK_H
