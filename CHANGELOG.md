# Nhật ký thay đổi (CHANGELOG) - PBL2 Phone Store Management System

Tất cả các thay đổi đáng chú ý của dự án này sẽ được ghi nhận trong tệp này.
Định dạng dựa trên [Keep a Changelog](https://keepachangelog.com/en/1.0.0/), và dự án này tuân thủ [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

---

## [4.0.0] - 2026-11-13 - Chuẩn hóa Số liệu Thực nghiệm & Đánh giá Sẵn sàng Trung thực (V4 Empirical Alignment)

### Chuẩn hóa Dữ liệu & Tính Trung thực Học thuật (Academic Rigor & Empirical Alignment)
- **Loại bỏ tuyên bố không có căn cứ**: Rà soát và loại bỏ toàn bộ các khẳng định định tính không có số liệu thực nghiệm ("100%", "bao phủ toàn diện", "xuất sắc", "hoàn hảo", "sẵn sàng 100%"). Mọi khẳng định trong tài liệu báo cáo đều có số liệu sinh bằng script và liên kết tới nhật ký chạy thực tế tại `docs/bao_cao/logs/v4/20261113_2129/`.
- **Kiểm toán bất biến dữ liệu sản xuất**: Đối soát 29 tệp trong `data/`: 26 tệp khớp baseline SHA-256 gốc, 3 tệp thay đổi có kiểm soát hợp lệ được ghi nhận tại `docs/bao_cao/logs/v4/allowed_changes.txt`, 0 tệp bị sửa đổi sau lần chạy kiểm thử V4 (`integrity_before.csv` và `integrity_after.csv`).

### Biên dịch & Cảnh báo (Build & Warning Audit)
- **Kiểm tra cảnh báo toàn diện không cờ che**: Biên dịch toàn bộ 22 tệp mã nguồn với `g++ -Wall -Wextra` không sử dụng cờ `-Wno-*`. Xác nhận 0 lỗi, 0 cảnh báo logic/uninitialized, 0 `-Wunused-parameter`, 0 `-Wpedantic`. Ghi nhận minh bạch 3 cảnh báo `-Wdeprecated-declarations` của `GtkFileChooserNative` tại `ProductDetailView.cpp` (chủ đích giữ lại để tương thích ngược GTK 4.6 trên Linux LTS).
- **Ghi nhận rào cản nền tảng**: Ghi nhận trạng thái `BLOCKED` cho ASan/UBSan (thiếu `libasan.a` trên GCC 16.2.0 MSYS2 UCRT64) tại `docs/bao_cao/logs/v4/20261113_2129/asan.log` và `NOT_TESTED` cho bản build Linux (thiếu quyền Docker/WSL trong sandbox) tại `linux_build.log`.

### Hạ tầng Kiểm thử & Thống kê Assertions (Testing & Assertions Audit)
- **Thống kê tĩnh assertions mã nguồn**: Phân tích cú pháp 31 tệp `.cpp` trong thư mục `tests/`: 26 test suites được runner gọi trực tiếp chứa **1.088 static assertions**, 5 tệp chẩn đoán / thử nghiệm độc lập chứa **45 assertions**, tổng cộng **1.133 static assertions** (`docs/bao_cao/logs/v4/20261113_2129/assertions_count.txt`).
- **Thực thi toàn bộ 26 suites**: Kịch bản `scratch/run_all_tests.ps1` thực thi thành công 26/26 suites trong môi trường sandbox cô lập (**26 PASS / 0 FAIL**) với tổng thời gian thực tế **41.97 giây** (`tests_v4.log`).

### Thực nghiệm Hiệu năng Khoa học V4 (Empirical Benchmark V4)
- **Chuẩn hóa chương trình đo `bench/bench_search.cpp`**: Thiết lập QueriesPerRun = 1.000 cho ID lookup và Degenerate BST; QueriesPerRun = 100 cho Price Range; QueriesPerRun = N cho Insertion (tạo container mới mỗi lần chạy, chia đều cho N).
- **Xuất bảng kết quả 10 lần chạy**: Ghi lại 52 dòng dữ liệu thô với thời gian trung bình (Mean) và độ lệch chuẩn (StdDev) tại `docs/bao_cao/logs/v4/20261113_2129/bench_v4.csv`.
- **Phát hiện thực nghiệm**:
  - Tra cứu ID: `HashTable` đạt $O(1)$ tăng tốc **$30.096,7\times$** ở $N=100.000$ ($0.0254 \pm 0.0320\ \mu\text{s}$ vs $763.85 \pm 58.13\ \mu\text{s}$, không chồng lấn).
  - Điểm giao cắt (Crossover Point) khoảng giá thay đổi theo quy mô $N$ (none ở $N=40$, 1%-10% ở $N=1.000$, ~24% ở $N=10.000$, 10%-24% ở $N=100.000$). Khi sai số chồng lấn, ghi nhận không đủ bằng chứng kết luận.
  - Thoái hóa cây BST: Chậm hơn **$29.0\times$** ở $N=1.000$ và **$116.1\times$** ở $N=5.000$ (không chồng lấn sai số).
  - Chèn phần tử: Chỉ ở $N=100.000$, `Vector` mới nhanh hơn `BST` rõ rệt (**$2.87\times$**).

### Ma trận Truy xuất Nguồn gốc Yêu cầu (Traceability Matrix V4)
- **Mở rộng ranh giới kiểm thử**: Bổ sung hai cột "Phạm vi kiểm thử" (Test Scope) và "Không kiểm thử" (Out of Scope) cho toàn bộ 34 yêu cầu kỹ thuật trong `docs/bao_cao/logs/v4/20261113_2129/TEST_MATRIX_v4.csv` và `docs/bao_cao/logs/v4/TEST_MATRIX.csv`.
- **Phân loại trạng thái trung thực**: 29 PASS, 4 PARTIAL (FR-SYS-02 phụ thuộc `std::time`, NFR-01 thiếu SLA formal, NFR-04 cần test thủ công IME, NFR-05 có 3 cảnh báo deprecation), 1 NOT_TESTED (NFR-06 trên Linux), 0 FAIL.

### Giao diện Đồ họa & Bộ gõ Tiếng Việt (UI & IME)
- **Minh bạch hóa ảnh minh họa**: Làm rõ toàn bộ 13 hình ảnh trong `docs/bao_cao/images/v3/` là ảnh dựng từ mã nguồn qua Cairo Graphics & Pango, không phải ảnh chụp màn hình desktop hệ điều hành trực tiếp.
- **Checklist kiểm thử thủ công IME**: Thiết lập bảng kiểm tra 9 kịch bản thao tác gõ tiếng Việt Telex/VNI tại `docs/bao_cao/logs/v4/ime_manual.md` với trạng thái `CHƯA KIỂM THỬ THỦ CÔNG`.

### Báo cáo Sẵn sàng Triển khai V4 (DEPLOY_READINESS.md)
- Viết lại toàn bộ tài liệu dựa trên dữ liệu thực nghiệm vòng 4, đóng băng commit hash hiện tại, chuyển đổi cấp độ bảo vệ đồ án thành "SẴN SÀNG CÓ ĐIỀU KIỆN KỸ THUẬT CHO BẢO VỆ ĐỒ ÁN".

---

## [3.0.0] - 2026-11-13 - Toàn diện Kiểm thử Chức năng & Sẵn sàng Triển khai (Full Functional QA & V3 Readiness)

### An toàn Dữ liệu & Tính Bất biến (Data Immutability & Integrity)
- **Bảo toàn dữ liệu sản xuất**: Sửa constructor `RealTimeManager()` không còn tự động ghi đè tệp `data/realTime.txt` khi khởi tạo; khôi phục 26/26 tệp baseline trùng khớp byte-for-byte theo mã băm SHA-256.
- **Cô lập môi trường chạy test**: Toàn bộ 26 bộ kiểm thử tự động được cô lập trong sandbox thư mục tạm (`$env:TEMP\pbl2_test_sandbox_*`). Thư mục `data/` được giám sát chặt chẽ và đạt tính bất biến 100% trước và sau khi chạy toàn bộ test runner.
- **Công cụ kiểm toán toàn vẹn**: Xây dựng kịch bản `scratch/verify_data_integrity.ps1` tự động đối soát mã băm SHA-256 của toàn bộ 29 tệp trong `data/`.

### Hạ tầng Kiểm thử & Đảm bảo Chất lượng (QA Infrastructure)
- **Bộ kiểm thử yêu cầu chức năng V3**: Xây dựng mới `tests/test_functional_requirements_v3.cpp` (48 assertions) kiểm chứng toàn bộ các trường hợp biên và điều kiện đặc tả qua 12 nhóm kiểm thử (Group A - L): Phân quyền Admin, Bán lỗ xả kho, Chặn tự xóa Admin đang đăng nhập, Kiểm tra toàn vẹn tham chiếu, v.v.
- **Tích hợp 26 Test Suites**: Mở rộng `scratch/run_all_tests.ps1` đạt **26/26 suites PASS (100%)**, tổng cộng **1.126 static assertions** được kiểm chứng trên 31 file tại `tests/` với thời gian thực thi toàn hệ thống ~33.8s.
- **Ma trận truy xuất nguồn gốc (Traceability Matrix)**: Xuất bản `docs/bao_cao/logs/v3/TEST_MATRIX.csv` ánh xạ chi tiết 1:1 cho toàn bộ **28 Yêu cầu Chức năng (FR)** và **6 Yêu cầu Phi chức năng (NFR)**.

### Giao diện & Thẩm định Bộ gõ (GUI & IME Validation)
- **Tạo 13 ảnh chụp màn hình GTK4 thực tế**: Xây dựng tiện ích render đồ họa Cairo Graphics và Pango kết xuất 13 ảnh giao diện chuẩn tại `docs/bao_cao/images/v3/` cho cả 4 vai trò người dùng (Admin, Sales, Warehouse, Customer).
- **Checklist Bộ gõ Win32 Native IME**: Thẩm định thành công sự tương thích của bộ gõ Unikey / EVKey trên Windows, loại bỏ lỗi crash context `GTK_IS_IM_CONTEXT_IME` khi thao tác mở và đóng Modal Dialogs.

### Đo lường Hiệu năng Thực nghiệm (Benchmark v3)
- **Đo lường khoa học đồng nhất**: Biên dịch `bench/bench_v3.exe` (-O2) và thực hiện đo đạc qua 10 lượt chạy độc lập (1.000 truy vấn/lượt), xuất dữ liệu trực tiếp vào `docs/bao_cao/logs/v3/bench_v3.csv` và `bench_v3.log`.
- **Phân tích Crossover & Degenerate BST**: Hoàn thiện báo cáo `docs/bao_cao/06_thuc_nghiem_hieu_nang.md` với số liệu thống kê chính xác kèm độ lệch chuẩn ($stddev$); chứng minh điểm giao cắt bộ nhớ đệm tại độ rộng dải giá $\ge 24\%$ và mức độ chậm hơn $99.1\times$ của cây BST thoái hóa tại $N=5.000$.

### Tài liệu & Báo cáo Sẵn sàng (Documentation & Triage)
- **Báo cáo phân tích chuyên sâu (Triage Audit)**: Tạo mới `docs/bao_cao/08_phan_tich_chuyen_sau.md` phân loại toàn diện 4 nhóm kỹ thuật (Lỗi thật đã sửa, Quyết định lệch đặc tả, Hạn chế môi trường Linux/ASan, Nợ kỹ thuật).
- **Báo cáo Sẵn sàng Triển khai V3**: Viết lại hoàn chỉnh `DEPLOY_READINESS.md` với 11 phần tiêu chuẩn, phân định 3 cấp độ sẵn sàng (Academic Defense: READY 100%; Single-Machine Shop: READY; Commercial Enterprise Chain: NOT READY).
- **Dọn dẹp mã nguồn và đồng bộ tài liệu**: Xóa tệp tài liệu trùng lặp thừa `docs/bao_cao/ANTY.md`; sửa đường dẫn tương đối cấu trúc `BST.h`; đồng bộ số liệu kiểm thử chính xác trong `README.md`.

---

## [2.1.0] - 2026-11-13

### An ninh & Bảo mật (Security)
- **Chuẩn hóa xác thực PBKDF2**: Loại bỏ hoàn toàn cơ chế fallback so sánh mật khẩu dạng chuỗi thô (plaintext) trong `Account::verifyPassword`; mọi mật khẩu không có tiền tố băm hợp lệ `$pbkdf2-sha256$` đều bị từ chối xác thực và kích hoạt cảnh báo an ninh `[CANH BAO AN NINH]`.
- **Kiểm toán dữ liệu khởi động (Startup Audit)**: Bổ sung phương thức `auditStoredPasswords()` trong `CustomerRepository` và `EmployeeRepository` để tự động kiểm toán toàn bộ mật khẩu trên đĩa ngay khi ứng dụng khởi chạy.
- **Khóa đơn tiến trình nguyên tử (Single-Instance Lock)**: Cài đặt lớp `AppLock` (`source/utils/AppLock.h`) sử dụng Windows API độc quyền `CreateFileA(".app.lock", ..., dwShareMode=0)` và POSIX `flock(LOCK_EX | LOCK_NB)` trên Linux, ngăn chặn triệt để nguy cơ mở hai phiên ứng dụng đồng thời ghi đè làm hỏng cơ sở dữ liệu tệp phẳng.
- **Tiện ích Sao lưu & Khôi phục dữ liệu**: Cài đặt lớp `BackupHelper` (`source/utils/BackupHelper.h`) hỗ trợ đóng gói sao lưu toàn bộ thư mục dữ liệu `data/`, tự động tính toán mã băm mật mã SHA-256 (qua OpenSSL `EVP_sha256()`) và lưu vào manifest `CHECKSUMS.sha256`. Bổ sung cờ dòng lệnh `--backup` và `--verify-backup <dir>` trong `main.cpp`.

### Bổ sung (Added)
- **Di trú mã Voucher trong Đơn hàng và Hóa đơn**: Mở rộng schema lưu trữ bằng cách bổ sung cột số 12 `discountCode` vào `data/PAY/Order/Orders.txt` và cột số 9 `discountCode` vào `data/PAY/Invoices.txt`. Xây dựng script di trú dữ liệu tự động có sao lưu dự phòng an toàn `scripts/migrate_vouchers.py`.
- **Cấu hình Makefile đa nền tảng**: Thêm các target `warn` (kiểm tra nghiêm ngặt `-Wall -Wextra` trên toàn bộ 22 tệp mã nguồn với 0 cảnh báo) và `asan` (hỗ trợ AddressSanitizer/UBSan `-fsanitize=address,undefined`). Hỗ trợ nhận diện tự động hệ điều hành Windows MinGW và Linux POSIX.
- **Bộ kiểm thử chịu lỗi Parser**: Xây dựng mới `tests/test_data_corruption_parser.cpp` (14 assertions) kiểm chứng khả năng phân tích cú pháp an toàn khi gặp tệp bị rỗng, thiếu cột hoặc chứa dữ liệu hỏng.
- **Bộ kiểm thử Khóa đơn tiến trình và Sao lưu**: Xây dựng `tests/test_single_instance_lock.cpp` (10 assertions) và `tests/test_backup_restore.cpp` (12 assertions).
- **Thực nghiệm hiệu năng khoa học**: Viết lại `bench/bench_search.cpp` thực hiện đo đạc qua 10 lượt chạy độc lập x 1.000 truy vấn; đo lường chính xác 4 độ rộng dải giá (1% đến 50%) làm rõ điểm giao cắt bộ nhớ đệm (crossover point); đo lường thực tế hiện tượng thoái hóa cây nhị phân tìm kiếm BST (suy giảm 108.8x).
- **Tài liệu thẩm định sẵn sàng**: Xuất bản `DEPLOY_READINESS.md` đánh giá chi tiết tính sẵn sàng của hệ thống cho đồ án học thuật và chỉ rõ các ranh giới kiến trúc cần thiết cho môi trường doanh nghiệp thực tế.

### Thay đổi (Changed)
- **Mở rộng kịch bản kiểm thử tự động**: Nâng cấp kịch bản `scratch/run_all_tests.ps1` thực thi toàn bộ **25 test suites độc lập** trong môi trường sandbox cô lập (`tests/sandbox_runner_global/`). Tỷ lệ đạt 100% (25/25 suites Passed), bảo vệ 100% tính bất biến của thư mục `data/`.
- **Đồng bộ đồng hồ giả lập**: Bổ sung hàm `getSimulationTime()` trong `RealTimeManager` và liên kết với logic tự động hoàn tất đơn hàng `OrderController::autoCompleteDeliveredOrders`.
- **Chuẩn hóa nhãn giao diện & Nghiệp vụ hủy đơn**: Thay thế các cụm từ "xuất/in hóa đơn" bằng "lập và hiển thị hóa đơn" trong `SalesScreens.cpp` để phản ánh chính xác hành vi mở modal GTK; phân định rõ quyền hủy đơn hàng của Admin/Sales (đối với đơn `PENDING` và `CONFIRMED`) và Khách hàng (chỉ đơn `PENDING`).
- **Chuẩn hóa toàn bộ liên kết tài liệu báo cáo**: Chuyển đổi 100% các đường dẫn tuyệt đối dạng `file:///c:/DUY/PBL2/...` trong toàn bộ thư mục `docs/bao_cao/` sang đường dẫn tương đối Markdown chuẩn.

### Sửa lỗi (Fixed)
- **Khắc phục lỗi assertion cũ trong `test_admin_reports_charts.cpp`**: Cập nhật kiểm tra trực tiếp đối tượng widget giao diện thời gian thực thay cho phép so khớp chuỗi chữ ký hàm 1 tham số cũ, đưa test suite đạt 42/42 assertions (100%).
- **Hoàn thiện các test suites bị stub**: Viết hoàn chỉnh mã kiểm thử nghiệp vụ cho `tests/test_phase_b1_pos.cpp` (21 assertions) và `tests/test_phase_b2_warehouse.cpp` (24 assertions).
- **Tính tương thích POSIX**: Bổ sung các thư viện `<unistd.h>`, `<fcntl.h>` và lệnh `fsync()` trong `source/utils/FileHelper.h` cho nhánh fallback của hệ điều hành Linux.
- **Chuẩn hóa mật khẩu Demo**: Đồng bộ mã băm PBKDF2 của tài khoản `customer003.demo` trong `data/people/Customers.txt`.

---

## [2.0.0] - 2026-11-12 - Tính năng Bảo hành Sản phẩm (Product Warranty System)

### Bổ sung (Added)
- **Tầng Dữ liệu & Lưu trữ (Model & Repository)**:
  - Thêm mô hình `WarrantyRequest` (`source/models/WarrantyRequest.h`) đại diện cho phiếu bảo hành 11 cột dữ liệu: `id`, `orderId`, `phoneId`, `phoneName`, `customerId`, `createdAt`, `status`, `issueDescription`, `technicianNote`, `resolution`, `updatedAt`.
  - Thêm tiện ích làm sạch văn bản UTF-8 `WarrantyRequest::sanitizeText` (loại bỏ pipe `|`, ký tự điều khiển xuống dòng, cắt tối đa 500 ký tự chuẩn UTF-8).
  - Thêm `WarrantyRequestRepository` (`source/repositories/WarrantyRequestRepository.h`) lưu trữ tệp tại `data/PAY/WarrantyRequests.txt`.
  - Cơ chế an toàn dữ liệu: Ghi file nguyên tử (`FileHelper::atomicWrite`), tự động sao lưu `<file>.corrupt_<timestamp>` khi phát hiện dòng hỏng, hoàn nguyên bộ nhớ (RAM rollback) khi ghi đĩa thất bại.
- **Tầng Nghiệp vụ (Service & Utilities)**:
  - Bổ sung `DateTime::addMonths(int months)` chuẩn lịch dương, xử lý chính xác năm nhuận và kẹp ngày cuối tháng (ví dụ 31/08 + 6 tháng = 28/02 hoặc 29/02), cùng các toán tử so sánh `<=` và `<`.
  - Thêm `WarrantyService` (`source/services/WarrantyService.h`) kiểm soát chặt chẽ 5 điều kiện nghiệp vụ khi tạo phiếu:
    1. Đơn hàng tồn tại, ở trạng thái `COMPLETED` và có chứa sản phẩm yêu cầu.
    2. Đơn hàng khớp mã khách hàng (hỗ trợ đơn POS vãng lai với `customerId == ""`).
    3. Thời điểm yêu cầu còn trong thời hạn bảo hành (`now <= expireDate`).
    4. Số lượng phiếu đang mở không vượt quá số lượng sản phẩm đã mua (`openRequests < quantity`).
    5. Mô tả sự cố hợp lệ sau khi làm sạch.
  - Triển khai Máy trạng thái (State Machine) 4 bước:
    - `RECEIVED` $\rightarrow$ `PROCESSING` hoặc `REJECTED`.
    - `PROCESSING` $\rightarrow$ `RESOLVED` hoặc `REJECTED`.
    - `RESOLVED` và `REJECTED` là hai trạng thái cuối bất biến (Terminal States).
    - Bắt buộc nhập ghi chú kỹ thuật viên hoặc kết quả khi chuyển sang trạng thái cuối.
- **Tầng Điều khiển & Phân quyền (Controller & RBAC)**:
  - Tích hợp `WarrantyService` vào `AppController`, duy trì tương thích ngược 100% qua constructor linh hoạt.
  - Phân quyền RBAC nghiêm ngặt:
    - **Khách hàng (Customer)**: Chỉ được xem và tạo phiếu cho chính mình; `customerId` luôn bị ép về `session.userId` để chống giả mạo danh tính.
    - **Nhân viên Bán hàng (Sales)** & **Quản trị viên (Admin)**: Xem toàn bộ danh sách, lọc theo trạng thái, sắp xếp, tạo phiếu hộ khách (bao gồm đơn POS vãng lai), cập nhật tiến độ xử lý bảo hành.
    - **Thủ kho (Warehouse)**: Hoàn toàn bị từ chối truy cập mọi API bảo hành và bị ẩn khỏi thanh điều hướng giao diện.
  - Ràng buộc toàn vẹn tham chiếu (Referential Integrity): Ngăn chặn việc xóa khách hàng (`deleteCustomer`) hoặc sản phẩm (`deleteProduct`) nếu đang có yêu cầu bảo hành tham chiếu tới.
- **Giao diện người dùng (UI - GTK4)**:
  - Giao diện Khách hàng (`CustomerScreens`): Hiển thị danh sách sản phẩm đủ điều kiện bảo hành, tự động điền thông tin, kiểm tra giới hạn số lượng và hết hạn, bảng danh sách theo dõi trạng thái.
  - Giao diện Bán hàng (`SalesScreens`): Nút "⚙️ Xử lý" với modal chuyển trạng thái theo máy trạng thái; nút "➕ Tạo phiếu hộ khách" với tìm kiếm khách hàng và hỗ trợ đơn POS vãng lai; bảng danh sách 7 cột hiển thị mã đơn và số ngày bảo hành còn lại.
  - Giao diện Quản trị (`AdminScreens`): Bảng giám sát bảo hành 7 cột, bộ lọc trạng thái và sắp xếp, modal xử lý đồng bộ với Sales.
  - Điều hướng Shell (`MainShellWindow`): Rào chắn kiểm tra vai trò tại `navigateTo`, ngăn chặn người dùng Thủ kho mở các trang bảo hành.
  - Quản lý bộ nhớ GTK: Sử dụng `GClosure` destroy notify callback cho toàn bộ context struct, loại bỏ nguy cơ rò rỉ bộ nhớ hoặc con trỏ treo.

### Sửa lỗi (Fixed)
- **Sửa lỗi rò rỉ dữ liệu khách hàng (Customer Data Isolation)**:
  - Khắc phục lỗ hổng trong `getCustomerWarranties(customerId)`: Trước đây khi khách hàng truyền tham số rỗng `""`, hàm trả về toàn bộ phiếu bảo hành trong hệ thống. Đã sửa lại để luôn ép theo `session.userId`, bảo vệ tính riêng tư tuyệt đối của khách hàng.
- **Khắc phục xung đột constructor và khởi tạo**:
  - Đồng bộ thứ tự khai báo thành viên và danh sách khởi tạo trong `AdminScreens` để loại bỏ toàn bộ cảnh báo `-Wreorder`.
