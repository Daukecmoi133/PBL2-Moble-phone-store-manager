#ifndef REVIEW_MANAGER_H
#define REVIEW_MANAGER_H

#include "../../UI/viewmodels/ReviewViewModel.h"
#include "../core/Algorithms.h"
#include "../core/Vector.h"
#include "DateTime.h"
#include "FileHelper.h"
#include "PathHelper.h"
#include "SchemaHelper.h"
#include "StringHelper.h"
#include "TextCodec.h"
#include <ctime>
#include <fstream>
#include <sstream>
#include <string>

/**
 * @file ReviewManager.h
 * @brief Tiện ích quản lý lưu trữ và truy vấn đánh giá sản phẩm (Product Reviews)
 *        trên tệp văn bản `data/Device/ProductReviews.txt`.
 *
 * Cơ chế hoạt động:
 *  - Định vị tệp qua `PathHelper` để tương thích với cả môi trường chạy thực tế và sandbox.
 *  - Đọc dữ liệu an toàn với `StringHelper::stripUtf8Bom`, kiểm định dòng tiêu đề bằng
 *    `SchemaHelper::inspectFirstLine`, tách trường giữ rỗng bằng `TextCodec::splitFields`.
 *  - Ghi đè tệp nguyên tử qua `FileHelper::atomicWrite` kèm escape ký tự đặc biệt để
 *    tránh hỏng dữ liệu khi người dùng nhập `|`, xuống dòng hoặc dấu `\`.
 */
class ReviewManager {
private:
  /// Chuẩn hóa chuỗi thời gian đánh giá về định dạng thống nhất qua DateTime nếu hợp lệ.
  static std::string normalizeReviewTime(const std::string &rawTime) {
    DateTime dt(0, 0, 0, 0, 0, 0);
    if (DateTime::tryParse(rawTime, dt)) {
      return dt.toString();
    }
    return rawTime;
  }

public:
  /// Lấy đường dẫn thực tế tới tệp lưu trữ đánh giá sản phẩm.
  static std::string getFilePath() {
    std::string resolved =
        PathHelper::resolveDataPath("data/Device/ProductReviews.txt");
    if (resolved.empty()) {
      resolved = "data/Device/ProductReviews.txt";
    }
    return resolved;
  }

  /**
   * @brief Nạp toàn bộ danh sách đánh giá sản phẩm từ tệp dữ liệu.
   *
   * Tự động loại bỏ UTF-8 BOM, phân loại dòng đầu tiên qua `SchemaHelper`, giải mã
   * escape qua `TextCodec` và kẹp số sao đánh giá trong khoảng hợp lệ [1, 5].
   */
  static Vector<ProductReviewViewModel> loadAllReviews() {
    Vector<ProductReviewViewModel> list;
    std::string path = getFilePath();
    std::ifstream file(path);
    if (!file.is_open()) {
      return list;
    }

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
            SchemaHelper::PRODUCT_REVIEWS_HEADER,
            {},
            path,
            [](const std::string &l) {
              return SchemaHelper::looksLikePrefixedRecord(l, "PHN");
            });
        if (kind != SchemaHelper::FirstLineKind::DATA_ROW) {
          continue;
        }
      }

      Vector<std::string> parts = TextCodec::splitFields(line, '|');
      if (parts.getSize() >= 6) {
        std::string pId = StringHelper::trim(TextCodec::unescape(parts[0]));
        std::string cId = StringHelper::trim(TextCodec::unescape(parts[1]));
        std::string cName = TextCodec::unescape(parts[2]);
        std::string starsStr = StringHelper::trim(parts[3]);
        std::string cmt = TextCodec::unescape(parts[4]);
        std::string time = StringHelper::trim(TextCodec::unescape(parts[5]));

        if (pId.empty() || cId.empty()) continue;

        int stars = 5;
        try {
          stars = std::stoi(starsStr);
          if (stars < 1) stars = 1;
          if (stars > 5) stars = 5;
        } catch (...) {
          stars = 5;
        }
        list.push_back(
            ProductReviewViewModel(pId, cId, cName, stars, cmt, time));
      }
    }
    return list;
  }

  /**
   * @brief Ghi toàn bộ danh sách đánh giá xuống đĩa theo cơ chế nguyên tử (atomicWrite).
   * @return true nếu ghi và đồng bộ tệp thành công.
   */
  static bool saveAllReviews(const Vector<ProductReviewViewModel> &all) {
    std::string path = getFilePath();
    return FileHelper::atomicWrite(path, [&](std::ofstream &file) {
      file << SchemaHelper::PRODUCT_REVIEWS_HEADER << "\n";
      for (const auto &r : all) {
        file << TextCodec::escapeField(r.phoneId) << "|"
             << TextCodec::escapeField(r.customerId) << "|"
             << TextCodec::escapeField(r.customerName) << "|"
             << r.ratingStars << "|"
             << TextCodec::escapeField(r.comment) << "|"
             << TextCodec::escapeField(normalizeReviewTime(r.reviewTime))
             << "\n";
      }
      return file.good();
    });
  }

  /// Lấy danh sách đánh giá của một sản phẩm, sắp xếp mới nhất lên đầu.
  static Vector<ProductReviewViewModel>
  getReviewsForProduct(const std::string &phoneId) {
    Vector<ProductReviewViewModel> all = loadAllReviews();
    Vector<ProductReviewViewModel> res;
    for (const auto &r : all) {
      if (r.phoneId == phoneId) {
        res.push_back(r);
      }
    }
    // Đảo ngược để bài mới nhất lên đầu
    CoreAlgo::reverse(res);
    return res;
  }

  /// Lấy lịch sử đánh giá của một khách hàng, sắp xếp mới nhất lên đầu.
  static Vector<ProductReviewViewModel>
  getReviewsForCustomer(const std::string &customerId) {
    Vector<ProductReviewViewModel> all = loadAllReviews();
    Vector<ProductReviewViewModel> res;
    for (const auto &r : all) {
      if (r.customerId == customerId) {
        res.push_back(r);
      }
    }
    CoreAlgo::reverse(res);
    return res;
  }

  /// Kiểm tra khách hàng đã từng đánh giá sản phẩm tương ứng hay chưa.
  static bool hasCustomerReviewedProduct(const std::string &phoneId,
                                         const std::string &customerId) {
    if (phoneId.empty() || customerId.empty())
      return false;
    Vector<ProductReviewViewModel> all = loadAllReviews();
    for (const auto &r : all) {
      if (r.phoneId == phoneId && r.customerId == customerId) {
        return true;
      }
    }
    return false;
  }

  /// Tra cứu bản ghi đánh giá theo cặp khóa `(phoneId, customerId)`.
  static ProductReviewViewModel
  getCustomerReview(const std::string &phoneId, const std::string &customerId) {
    if (phoneId.empty() || customerId.empty())
      return ProductReviewViewModel();
    Vector<ProductReviewViewModel> all = loadAllReviews();
    for (const auto &r : all) {
      if (r.phoneId == phoneId && r.customerId == customerId) {
        return r;
      }
    }
    return ProductReviewViewModel();
  }

  /**
   * @brief Thêm mới hoặc cập nhật đánh giá hiện có của khách hàng cho một sản phẩm.
   *
   * Bảo đảm ràng buộc mỗi cặp `(phoneId, customerId)` chỉ có duy nhất một bản ghi
   * đánh giá trước khi ghi nguyên tử xuống tệp.
   */
  static bool upsertReview(const ProductReviewViewModel &review) {
    Vector<ProductReviewViewModel> all = loadAllReviews();
    bool found = false;
    for (auto &r : all) {
      if (r.phoneId == review.phoneId && r.customerId == review.customerId) {
        r.ratingStars = review.ratingStars;
        r.comment = review.comment;
        r.reviewTime = normalizeReviewTime(review.reviewTime);
        if (!review.customerName.empty())
          r.customerName = review.customerName;
        found = true;
        break;
      }
    }
    if (!found) {
      ProductReviewViewModel normalized = review;
      normalized.reviewTime = normalizeReviewTime(review.reviewTime);
      all.push_back(normalized);
    }

    return saveAllReviews(all);
  }

  /// Bí danh (alias) tương thích ngược gọi tới `upsertReview`.
  static bool saveReview(const ProductReviewViewModel &review) {
    return upsertReview(review);
  }

  /// Lấy chuỗi thời gian hiện tại của hệ thống theo định dạng `dd/MM/yyyy HH:mm:ss`.
  static std::string getCurrentTimeString() {
    std::time_t now = std::time(nullptr);
    std::tm *tm_now = std::localtime(&now);
    char buf[64];
    if (tm_now) {
      std::strftime(buf, sizeof(buf), "%d/%m/%Y %H:%M:%S", tm_now);
      return std::string(buf);
    }
    return "01/01/2026 00:00:00";
  }
};

#endif // REVIEW_MANAGER_H
