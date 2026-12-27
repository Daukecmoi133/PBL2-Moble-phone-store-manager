#ifndef PRICING_CALCULATOR_H
#define PRICING_CALCULATOR_H

#include "../core/Algorithms.h"
#include "../core/Vector.h"
#include "../models/Common.h"
#include "StringHelper.h"
#include <cmath>
#include <sstream>
#include <string>

/**
 * @file PricingCalculator.h
 * @brief Nguồn chân lý duy nhất (Single Source of Truth) cho nghiệp vụ tính giá,
 *        giảm giá và thuế VAT dùng chung giữa Giỏ hàng, Checkout, POS, Order,
 *        Invoice và Báo cáo (D1, AUD-02, AUD-12).
 *
 * Quy tắc kế toán và làm tròn chính thức:
 *  1. Tiền hàng (subtotal) được tính trước thuế VAT.
 *  2. Giảm giá (% có trần hoặc số tiền cố định) áp dụng TRƯỚC VAT trên subtotal
 *     và được kẹp không vượt quá subtotal.
 *  3. Thuế suất VAT cấu hình trong StoreSettings.txt (mặc định 8% = 0.08) nhân
 *     trên phần tiền sau giảm giá: taxableAmount = max(0, subtotal - discount).
 *  4. Chỉ làm tròn MỘT LẦN ở kết quả tổng cuối bằng `std::llround`, bảo toàn bất
 *     biến số nguyên VND: `subtotal - discountAmount + vatAmount == grandTotal`.
 *  5. Chứng từ cũ trước khi áp dụng VAT giữ nguyên trạng thái (`vatApplied = false`),
 *     KHÔNG tự ý tính lại làm sai lệch dữ liệu lịch sử.
 */

/// Cấu trúc lưu chi tiết các thành phần giá sau khi tính toán (đơn vị VND nguyên).
struct PricingBreakdown {
    double subtotal = 0.0;       ///< Tổng tiền hàng trước giảm giá và trước VAT.
    double discountAmount = 0.0; ///< Số tiền giảm giá thực tế đã được kẹp <= subtotal.
    double taxableAmount = 0.0;  ///< Cơ sở tính thuế VAT (= subtotal - discountAmount).
    double vatRate = 0.0;        ///< Thuế suất VAT dạng hệ số trong đoạn [0.0, 1.0].
    double vatAmount = 0.0;      ///< Tiền thuế VAT đã đồng bộ với tổng cuối nguyên VND.
    double grandTotal = 0.0;     ///< Tổng tiền khách phải thanh toán cuối cùng.
    bool vatApplied = true;      ///< Cờ xác định chứng từ có áp dụng VAT hay là dữ liệu cũ.
};

/**
 * @class PricingCalculator
 * @brief Tập hợp hàm tĩnh thuần túy (stateless) thực thi công thức tính giá,
 *        định dạng thuế suất và phân bổ doanh thu theo tỷ lệ.
 */
class PricingCalculator {
public:
    static constexpr double DEFAULT_VAT_RATE = 0.08;

    /**
     * @brief Chuẩn hóa thuế suất VAT về đoạn hợp lệ [0.0, 1.0], loại bỏ NaN/Inf/số âm.
     */
    static double sanitizeVatRate(double rate) {
        if (std::isnan(rate) || std::isinf(rate) || rate < 0.0) {
            return 0.0;
        }
        return CoreAlgo::minVal(rate, 1.0);
    }

    /**
     * @brief Phân tích chuỗi cấu hình thuế suất VAT (hỗ trợ cả `"8%"`, `"8"` lẫn `"0.08"`).
     * @param raw Chuỗi đầu vào từ UI hoặc tệp cấu hình.
     * @param outRate Kết quả thuế suất chuẩn hóa dạng hệ số [0.0, 1.0].
     * @return true nếu chuỗi hợp lệ, ngược lại trả về false.
     */
    static bool tryParseVatRate(const std::string& raw, double& outRate) {
        std::string s = StringHelper::trim(raw);
        if (s.empty()) return false;

        bool hasPercent = false;
        if (s.back() == '%') {
            hasPercent = true;
            s.pop_back();
            s = StringHelper::trim(s);
        }
        if (s.empty()) return false;

        try {
            size_t idx = 0;
            double v = std::stod(s, &idx);
            if (idx != s.size() || std::isnan(v) || std::isinf(v) || v < 0.0 || v > 100.0) {
                return false;
            }
            if (hasPercent || v > 1.0) {
                outRate = v / 100.0;
            } else {
                outRate = v;
            }
            return outRate >= 0.0 && outRate <= 1.0;
        } catch (...) {
            return false;
        }
    }

    /// Định dạng thuế suất VAT dạng hệ số gọn sạch để ghi xuống tệp cấu hình (ví dụ: `"0.08"`).
    static std::string formatVatRateDisk(double rate) {
        const double r = sanitizeVatRate(rate);
        std::ostringstream oss;
        oss << std::fixed;
        oss.precision(6);
        oss << r;
        std::string s = oss.str();
        size_t dot = s.find('.');
        if (dot != std::string::npos) {
            while (!s.empty() && s.back() == '0') {
                s.pop_back();
            }
            if (!s.empty() && s.back() == '.') {
                s.pop_back();
            }
        }
        if (s.empty()) return "0";
        return s;
    }

    /// Định dạng thuế suất VAT sang chuỗi phần trăm hiển thị trên UI (ví dụ: `"8%"`, `"10.5%"`).
    static std::string formatVatPercent(double rate) {
        const double pct = sanitizeVatRate(rate) * 100.0;
        long long roundedPct = std::llround(pct);
        if (std::fabs(pct - static_cast<double>(roundedPct)) < 1e-6) {
            return std::to_string(roundedPct) + "%";
        }
        std::ostringstream oss;
        oss << std::fixed;
        oss.precision(2);
        oss << pct;
        std::string s = oss.str();
        while (!s.empty() && s.back() == '0') s.pop_back();
        if (!s.empty() && s.back() == '.') s.pop_back();
        return s + "%";
    }

    /**
     * @brief Tính số tiền giảm giá thô trước làm tròn theo loại voucher (% hoặc cố định).
     *
     * Áp dụng trần `maxDiscountValue` nếu là giảm theo phần trăm và luôn kẹp kết quả
     * trong đoạn [0, subtotal] để tránh giảm âm hoặc vượt tiền hàng.
     */
    static double computeRawDiscount(double subtotal,
                                     DiscountType type,
                                     double value,
                                     double maxDiscountValue = 0.0) {
        if (subtotal <= 0.0 || value <= 0.0) return 0.0;
        double raw = 0.0;
        if (type == DiscountType::PERCENTAGE) {
            raw = subtotal * (value / 100.0);
            if (maxDiscountValue > 0.0 && raw > maxDiscountValue) {
                raw = maxDiscountValue;
            }
        } else {
            raw = value;
        }
        if (raw < 0.0) raw = 0.0;
        if (raw > subtotal) raw = subtotal;
        return raw;
    }

    /**
     * @brief Hàm lõi tính giá đầy đủ: giảm giá trước VAT và làm tròn 1 lần ở tổng cuối.
     *
     * Thực hiện `grandTotalInt = std::llround(taxableRaw * (1 + rate))` rồi suy ngược
     * `vatInt = grandTotalInt - taxableInt` (có kiểm soát trường hợp âm biên) để bảo đảm
     * tuyệt đối bất biến số nguyên VND: `subtotal - discountAmount + vatAmount == grandTotal`.
     */
    static PricingBreakdown compute(double subtotal, double rawDiscount, double vatRate) {
        PricingBreakdown pb;
        const double cleanSub = (subtotal > 0.0) ? subtotal : 0.0;
        const long long subInt = std::llround(cleanSub);
        const double clampedDiscRaw = CoreAlgo::clampVal(rawDiscount, 0.0, cleanSub);
        const double rate = sanitizeVatRate(vatRate);
        const double taxableRaw = CoreAlgo::maxVal(0.0, cleanSub - clampedDiscRaw);

        // Làm tròn MỘT lần ở kết quả tổng cuối bằng std::llround
        const long long grandTotalInt = std::llround(taxableRaw * (1.0 + rate));

        long long discInt = 0;
        long long taxableInt = 0;
        long long vatInt = 0;

        if (rate <= 0.0) {
            taxableInt = grandTotalInt;
            discInt = CoreAlgo::maxVal(0LL, subInt - taxableInt);
            vatInt = 0;
        } else {
            discInt = CoreAlgo::clampVal(std::llround(clampedDiscRaw), 0LL, subInt);
            taxableInt = CoreAlgo::maxVal(0LL, subInt - discInt);
            vatInt = grandTotalInt - taxableInt;
            if (vatInt < 0) {
                vatInt = 0;
                taxableInt = grandTotalInt;
                discInt = CoreAlgo::maxVal(0LL, subInt - taxableInt);
            }
        }

        pb.subtotal = static_cast<double>(subInt);
        pb.discountAmount = static_cast<double>(discInt);
        pb.taxableAmount = static_cast<double>(taxableInt);
        pb.vatRate = rate;
        pb.vatAmount = static_cast<double>(vatInt);
        pb.grandTotal = static_cast<double>(grandTotalInt);
        pb.vatApplied = true;
        return pb;
    }

    /// Tính bảng kê giá đầy đủ khi áp dụng trực tiếp thông số mã giảm giá (voucher).
    static PricingBreakdown computeWithVoucher(double subtotal,
                                               DiscountType type,
                                               double value,
                                               double maxDiscount,
                                               double vatRate) {
        const double rawDisc = computeRawDiscount(subtotal, type, value, maxDiscount);
        return compute(subtotal, rawDisc, vatRate);
    }

    /// Tính bảng kê giá đầy đủ từ số tiền giảm giá đã biết trước.
    static PricingBreakdown computeFromDiscountAmount(double subtotal,
                                                      double discountAmount,
                                                      double vatRate) {
        return compute(subtotal, discountAmount, vatRate);
    }

    /**
     * @brief Tái dựng PricingBreakdown từ dữ liệu chứng từ đã lưu trên đĩa.
     *
     * Bảo toàn nguyên trạng chứng từ lịch sử (nếu `vatApplied == false` thì giữ
     * `vatRate = 0`, `vatAmount = 0` và không áp thuế suất hiện hành lên đơn cũ).
     */
    static PricingBreakdown fromStored(double subtotal,
                                       double storedDiscount,
                                       double storedVatRate,
                                       double storedVatAmount,
                                       bool vatApplied) {
        PricingBreakdown pb;
        const long long subInt = std::llround(CoreAlgo::maxVal(0.0, subtotal));
        const long long discInt = CoreAlgo::clampVal(std::llround(CoreAlgo::maxVal(0.0, storedDiscount)), 0LL, subInt);
        const long long taxableInt = CoreAlgo::maxVal(0LL, subInt - discInt);
        const long long vatInt = vatApplied ? CoreAlgo::maxVal(0LL, std::llround(storedVatAmount)) : 0LL;

        pb.subtotal = static_cast<double>(subInt);
        pb.discountAmount = static_cast<double>(discInt);
        pb.taxableAmount = static_cast<double>(taxableInt);
        pb.vatRate = vatApplied ? sanitizeVatRate(storedVatRate) : 0.0;
        pb.vatAmount = static_cast<double>(vatInt);
        pb.grandTotal = static_cast<double>(taxableInt + vatInt);
        pb.vatApplied = vatApplied;
        return pb;
    }

    /// Tính doanh thu thuần sau giảm giá (chưa gồm thuế VAT) phục vụ thống kê báo cáo.
    static double computeNetRevenue(double subtotal, double discountAmount) {
        const long long subInt = std::llround(CoreAlgo::maxVal(0.0, subtotal));
        const long long discInt = CoreAlgo::clampVal(std::llround(CoreAlgo::maxVal(0.0, discountAmount)), 0LL, subInt);
        return static_cast<double>(CoreAlgo::maxVal(0LL, subInt - discInt));
    }

    /**
     * @brief Phân bổ tổng số tiền thuần (`targetNetTotal`) xuống từng dòng sản phẩm
     *        theo tỷ lệ giá trị gộp của từng dòng.
     *
     * Phần chênh lệch còn lại được dồn vào dòng cuối cùng (`targetNetTotal - allocated`)
     * để bảo đảm tổng các dòng sau phân bổ khớp chính xác 100% với `targetNetTotal`.
     */
    static Vector<double> allocateLineAmounts(const Vector<double>& lineGrossAmounts,
                                              double targetNetTotal) {
        const size_t n = lineGrossAmounts.size();
        Vector<double> result(n, 0.0);
        if (n == 0) return result;

        double grossSum = 0.0;
        for (double g : lineGrossAmounts) {
            if (g > 0.0) grossSum += g;
        }

        double allocated = 0.0;
        for (size_t i = 0; i < n; ++i) {
            if (i + 1 == n) {
                result[i] = targetNetTotal - allocated;
            } else if (grossSum > 0.0) {
                const double positiveGross = (lineGrossAmounts[i] > 0.0) ? lineGrossAmounts[i] : 0.0;
                result[i] = targetNetTotal * (positiveGross / grossSum);
                allocated += result[i];
            } else {
                result[i] = (i == 0) ? targetNetTotal : 0.0;
                allocated += result[i];
            }
        }
        return result;
    }
};

#endif // PRICING_CALCULATOR_H
