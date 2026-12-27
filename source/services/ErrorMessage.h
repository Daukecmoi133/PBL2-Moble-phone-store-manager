// ============================================================================
// ERROR MESSAGE / SERVICE ERROR CODES - Mã lỗi chuẩn hóa tầng nghiệp vụ
// ----------------------------------------------------------------------------
// Vai trò:
// - Định nghĩa tập mã lỗi có kiểu (enum class PhoneServiceError) cho các thao
//   tác nghiệp vụ sản phẩm và tồn kho, hỗ trợ phân loại lỗi nhất quán giữa tầng
//   Service và Controller/UI.
// Ràng buộc nghiệp vụ phản ánh qua mã lỗi:
// - Hợp lệ định dạng mã, chống trùng ID, kiểm tra giá/số lượng, kiểm tra hết
//   hàng, chặn xóa sản phẩm có tham chiếu giao dịch và lỗi đọc/ghi lưu trữ.
// ============================================================================
#ifndef ERRORMESSAGE_H
#define ERRORMESSAGE_H

// Tập mã lỗi chuẩn hóa cho các thao tác nghiệp vụ trên sản phẩm (PhoneService)
enum class PhoneServiceError {
  NONE = 0,                  // Thành công, không có lỗi
  INVALID_ID,                // Mã sản phẩm sai định dạng quy định
  DUPLICATE_ID,              // Mã sản phẩm đã tồn tại trong hệ thống
  NOT_FOUND,                 // Không tìm thấy sản phẩm theo mã yêu cầu
  INVALID_PRICE,             // Giá bán hoặc giá nhập không hợp lệ
  INVALID_QUANTITY,          // Số lượng nhập/xuất hoặc tồn kho không hợp lệ
  OUT_OF_STOCK,              // Tồn kho hiện tại không đủ đáp ứng yêu cầu
  REFERENCED_BY_TRANSACTION, // Không thể xóa vì đã tham chiếu trong giao dịch
  STORAGE_ERROR              // Lỗi đọc/ghi tệp dữ liệu lưu trữ
};

#endif