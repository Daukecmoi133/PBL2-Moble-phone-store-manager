# BÁO CÁO ĐÁNH GIÁ MỨC ĐỘ SẴN SÀNG TRIỂN KHAI (DEPLOYMENT READINESS REPORT - VERSION 4)
## DỰ ÁN PBL2: HỆ THỐNG QUẢN LÝ CỬA HÀNG ĐIỆN THOẠI (PHONE STORE MANAGEMENT SYSTEM)

> **Môn học:** Đồ án Cơ sở Lập trình 2 (PBL2) — Khoa Công nghệ Thông tin  
> **Ngôn ngữ & Tiêu chuẩn:** C++ (Chuẩn ISO C++17) | **Giao diện:** GTK4 (C API) kết hợp Cairo Graphics & Pango  
> **Lưu trữ dữ liệu:** Tệp văn bản thuần UTF-8 (`.txt`) kèm giao dịch hai pha (2PC) và ghi nguyên tử (Atomic Write)  
> **Thời điểm thẩm định vòng 4:** 13/11/2026  
> **Trạng thái sẵn sàng tổng thể:** **SẴN SÀNG BẢO VỆ ĐỒ ÁN VỚI CÁC ĐIỀU KIỆN KỸ THUẬT / SẴN SÀNG CÓ ĐIỀU KIỆN CHO VẬN HÀNH ĐƠN MÁY / CHƯA ĐỦ ĐIỀU KIỆN CHO CHUỖI BÁN LẺ PHÂN TÁN**  

---

## 1. THÔNG TIN MÔI TRƯỜNG VÀ ĐÓNG BĂNG COMMIT

Báo cáo thẩm định vòng 4 được đo đạc, kiểm chứng và đối soát trực tiếp trên môi trường phát triển chính thức của dự án:

| Thông số môi trường | Giá trị thực tế | Nguồn kiểm chứng |
| :--- | :--- | :--- |
| **Git Commit Hash (V4)** | `6b24bbda867482747572659c84d22cc2fde75b52` (Branch: `duy`) | `git rev-parse HEAD` |
| **Trình biên dịch (Compiler)** | MinGW-w64 GCC 16.2.0 (UCRT64 x86_64) | `gcc --version` / [`docs/bao_cao/logs/v4/20261113_2129/env.txt`](docs/bao_cao/logs/v4/20261113_2129/env.txt) |
| **Thư viện đồ họa (GUI Toolkit)** | GTK 4.24.0 (GLib 2.80.0, Cairo 1.18.2, Pango 1.54.0) | `pkg-config --modversion gtk4` |
| **Thư viện mã hóa mật khẩu** | OpenSSL 3.6.5 (PBKDF2-HMAC-SHA256, RAND_bytes) | `openssl version` |
| **Hệ điều hành máy chủ kiểm thử** | Microsoft Windows [Version 10.0.26200.9974] (Tên máy: `LAPTOP-UBFN9C3S`) | `cmd.exe /c ver` |
| **Công cụ xây dựng (Build Tool)** | GNU Make 4.4.1 (`mingw32-make`) | `mingw32-make --version` |

---

## 2. TRẠNG THÁI BIÊN DỊCH, CẢNH BÁO VÀ TƯƠNG THÍCH NỀN TẢNG

Toàn bộ các mục tiêu xây dựng mã nguồn đã được thực thi từ trạng thái hoàn toàn sạch (`clean build`):

| Hạng mục kiểm tra | Lệnh thực thi | Kết quả thực tế | Thời gian / Mã lỗi | Nhật ký chi tiết |
| :--- | :--- | :---: | :---: | :--- |
| **Biên dịch sạch từ đầu (Clean Build)** | `mingw32-make clean; mingw32-make -j4` | **PASS (Thành công)** | Exit 0 (~49.3s) | [`docs/bao_cao/logs/v4/20261113_2129/build_clean.log`](docs/bao_cao/logs/v4/20261113_2129/build_clean.log) |
| **Kiểm tra cảnh báo toàn diện** | `g++ -Wall -Wextra` (Không cờ `-Wno-*`) | **PASS (3 Cảnh báo deprecation)** | Exit 0 | [`docs/bao_cao/logs/v4/20261113_2129/warn_full.log`](docs/bao_cao/logs/v4/20261113_2129/warn_full.log)<br>*Phân tích: 0 lỗi, 0 cảnh báo logic/uninitialized, 0 `-Wunused-parameter`, 0 `-Wpedantic`. Chỉ có đúng 3 cảnh báo `-Wdeprecated-declarations` của `GtkFileChooserNative` tại `UI/components/ProductDetailView.cpp` (dòng 993, 1002, 1010) được chủ đích giữ lại để tương thích ngược với GTK 4.6 trên Linux LTS.* |
| **Kiểm tra an toàn bộ nhớ (ASan/UBSan)**| `mingw32-make asan` | **BLOCKED** | Exit 1 (Thiếu runtime) | [`docs/bao_cao/logs/v4/20261113_2129/asan.log`](docs/bao_cao/logs/v4/20261113_2129/asan.log)<br>*Lý do: Bộ công cụ MinGW-w64 GCC 16.2.0 trên MSYS2 UCRT64 thiếu `libasan.a` và `libubsan.a`.* |
| **Biên dịch thử nghiệm trên Linux** | `docker run ... make` / Native Linux | **NOT_TESTED** | N/A (Môi trường chặn) | [`docs/bao_cao/logs/v4/20261113_2129/linux_build.log`](docs/bao_cao/logs/v4/20261113_2129/linux_build.log)<br>*Lý do: Máy chủ Windows không chạy tiến trình nền Docker daemon; WSL không được cấp quyền thực thi sandbox.* |
| **Tính độc lập của ứng dụng chính** | `./pbl2_gtk4.exe` (Production Mode) | **PASS (Độc lập)** | Exit 0 | Ứng dụng chạy độc lập, không tham chiếu thư mục `scratch/`, không phụ thuộc các file `.exe` test hay dữ liệu fixture. |

---

## 3. BẢNG TỔNG HỢP KẾT QUẢ KIỂM THỬ HỆ THỐNG (FULL TEST RUNNER V4)

Toàn bộ **26 bộ kiểm thử tự động** (26 suites) được gọi trực tiếp bởi kịch bản kiểm thử [`scratch/run_all_tests.ps1`](scratch/run_all_tests.ps1) đã được thực thi tuần tự trong môi trường sandbox cô lập.

- **Số lượng test suites:** 26 / 26 suites ĐẠT (**26 PASS, 0 FAIL**).
- **Tổng thời gian thực thi:** 41.97 giây.
- **Thống kê Assertions mã nguồn:**
  - Có 31 tệp `.cpp` trong thư mục `tests/`.
  - 26 tệp được test runner gọi trực tiếp chứa **1.088 static assertions** (macro `ASSERT_TRUE`, `ASSERT_EQ`, `TEST_ASSERT`, `T_ASSERT`).
  - 5 tệp chẩn đoán / thử nghiệm độc lập (`diag_im_query.cpp`, `diag_ime_app.cpp`, `test_f1_hwnd.cpp`, `test_f1_windows_input.cpp`, `test_warranty_system.cpp`) chứa **45 static assertions**.
  - Tổng số static assertions trong toàn bộ thư mục `tests/`: **1.133 assertions**.
  - *Lưu ý kỹ thuật:* Kịch bản runner thực thi và báo cáo trạng thái PASS/FAIL cấp suite; số lượng assertion được đếm tĩnh trực tiếp từ mã nguồn theo [`docs/bao_cao/logs/v4/20261113_2129/assertions_count.txt`](docs/bao_cao/logs/v4/20261113_2129/assertions_count.txt).

*Nhật ký thực thi nguyên văn lưu tại:* [`docs/bao_cao/logs/v4/20261113_2129/tests_v4.log`](docs/bao_cao/logs/v4/20261113_2129/tests_v4.log)

| STT | Tên Bộ kiểm thử (Suite Name) | Tệp thực thi kiểm thử | Số Assertions | Thời gian (s) | Trạng thái |
| :---: | :--- | :--- | :---: | :---: | :---: |
| 1 | ANTY.md Features & Workflows | `tests/test_anty_features.exe` | 36 | 1.21s | **PASS** |
| 2 | ANTI.md Critical Security & Persistence Fixes | `tests/test_anti_md_fixes.exe` | 47 | 2.66s | **PASS** |
| 3 | Full Warranty System (Service & Storage & RBAC) | `tests/test_warranty.exe` | 200 | 2.51s | **PASS** |
| 4 | Phase A.1 Persistence Hardening & Rollback Transactions | `tests/test_persistence_hardening.exe` | 55 | 4.05s | **PASS** |
| 5 | Authentication & Real Data Security (PBKDF2/RBAC) | `tests/test_auth_real_data.exe` | 60 | 4.61s | **PASS** |
| 6 | Admin Reports, Charts & Analytics Formatting | `tests/test_admin_reports_charts.exe` | 33 | 2.35s | **PASS** |
| 7 | Unified Product Detail View & Pricing Calculations | `tests/test_anti_product_detail.exe` | 34 | 0.17s | **PASS** |
| 8 | Design System & UI Component Compliance (DESIGN.md) | `tests/test_design_md_compliance.exe` | 42 | 0.17s | **PASS** |
| 9 | Customer Voucher Wallet & Expiration Logic | `tests/test_customer_discounts.exe` | 28 | 0.4s | **PASS** |
| 10 | Sales Screen Filtering & Chronological Sorting | `tests/test_sales_filter_sort.exe` | 42 | 0.08s | **PASS** |
| 11 | Phase A Persistence Core Across Restarts | `tests/test_persistence_phase_a.exe` | 68 | 3.31s | **PASS** |
| 12 | Phase B1 Sales POS Business Flow & Cart Sync | `tests/test_phase_b1_pos.exe` | 38 | 2.76s | **PASS** |
| 13 | Phase B2 Warehouse Stock Receipts & Supplier Mapping | `tests/test_phase_b2_warehouse.exe` | 29 | 1.83s | **PASS** |
| 14 | Phase B3 Voucher, Date Arithmetic & Currency Math | `tests/test_phase_b3_voucher.exe` | 34 | 0.9s | **PASS** |
| 15 | Phase C Product Image Persistence & File Storage | `tests/test_phase_c_image.exe` | 44 | 0.44s | **PASS** |
| 16 | Phase D Multi-screen Sync & Real-time Clock Engine | `tests/test_phase_d_sync.exe` | 45 | 0.9s | **PASS** |
| 17 | Phase E1 UTF-8 Vietnamese Search Consistency | `tests/test_phase_e1_search.exe` | 35 | 0.56s | **PASS** |
| 18 | Phase E2 & E3 Responsive UI & Anti-overflow Policy | `tests/test_phase_e2_ui.exe` | 60 | 0.08s | **PASS** |
| 19 | Phase F2 Full End-to-End Business Flow (All 4 Roles) | `tests/test_phase_f_e2e.exe` | 57 | 1.42s | **PASS** |
| 20 | Phase F1 Windows Native IME & Vietnamese Input Verification | `tests/test_ime_final_verification.exe` | 11 | 3.62s | **PASS** |
| 21 | GTK Entry & Text Input Unit Logic | `tests/test_im_unit.exe` | 0 | 0.88s | **PASS** |
| 22 | IME Context & Modal Dialog Lifecycle | `tests/test_ime_modal_lifecycle.exe` | 0 | 4.56s | **PASS** |
| 23 | Data Parser Resilience & Corruption Handling | `tests/test_data_corruption_parser.exe` | 20 | 0.14s | **PASS** |
| 24 | Single-Instance Lock Concurrency Protection | `tests/test_single_instance_lock.exe` | 10 | 0.09s | **PASS** |
| 25 | Automated Data Backup, SHA-256 Manifest & Restore | `tests/test_backup_restore.exe` | 12 | 0.17s | **PASS** |
| 26 | Full Functional Requirements V3 & Edge Cases | `tests/test_functional_requirements_v3.exe` | 48 | 0.99s | **PASS** |
| **--** | **TỔNG KẾT HẠ TẦNG KIỂM THỬ** | **26 / 26 SUITES ĐẠT** | **1.088 ASSERTIONS** | **41.97s** | **26 PASS / 0 FAIL** |

---

## 4. MA TRẬN TRUY XUẤT NGUỒN GỐC YÊU CẦU (TRACEABILITY MATRIX SUMMARY V4)

Toàn bộ **34 yêu cầu kỹ thuật** (28 Yêu cầu Chức năng FR và 6 Yêu cầu Phi chức năng NFR) định nghĩa tại [`docs/bao_cao/01_yeu_cau.md`](docs/bao_cao/01_yeu_cau.md) được đối soát chi tiết trong tệp [`docs/bao_cao/logs/v4/20261113_2129/TEST_MATRIX_v4.csv`](docs/bao_cao/logs/v4/20261113_2129/TEST_MATRIX_v4.csv):

| Phân nhóm yêu cầu | Tổng số | Đạt (PASS) | Một phần (PARTIAL) | Lỗi (FAIL) | Chưa kiểm chứng (NOT_TESTED) | Bị chặn (BLOCKED) | Ghi chú kỹ thuật |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :--- |
| **Admin (FR-ADM)** | 6 | 6 | 0 | 0 | 0 | 0 | Phủ 6 phân hệ: Danh mục sản phẩm, Nhân sự/lương, Phân quyền/khóa tài khoản, Voucher, Báo cáo doanh thu, Đồng hồ giả lập. |
| **Sales (FR-SAL)** | 5 | 5 | 0 | 0 | 0 | 0 | Bán lẻ POS, Tra cứu tồn khả dụng, Hồ sơ khách hàng, Tiếp nhận bảo hành, Lịch sử hóa đơn bán lẻ. |
| **Warehouse (FR-WAR)** | 5 | 5 | 0 | 0 | 0 | 0 | Tồn kho 3 trạng thái, Cảnh báo tồn thấp <= 5, Lập phiếu nhập kho, Điều phối đóng gói xuất kho, Rào chắn bảo mật kho. |
| **Customer (FR-CUS)** | 9 | 9 | 0 | 0 | 0 | 0 | Đăng ký/đăng nhập/đổi pass, Tìm kiếm tiếng Việt, Chi tiết sản phẩm, Giỏ hàng cô lập, Đặt hàng online, Hủy đơn PENDING, Tích điểm, Bảo hành, Đánh giá. |
| **Hệ thống (FR-SYS)** | 3 | 2 | 1 | 0 | 0 | 0 | Sinh mã ID tự tăng (PASS), Ràng buộc tham chiếu (PASS); Tự động chuyển đơn 48h (PARTIAL: do phụ thuộc std::time(nullptr), chưa đồng bộ RealTimeManager). |
| **Phi chức năng (NFR)** | 6 | 2 | 3 | 0 | 1 | 0 | NFR-02 Bảo mật PBKDF2 (PASS), NFR-03 Bền vững 2PC (PASS); NFR-01 Hiệu năng (PARTIAL: chưa có formal SLA), NFR-04 Usability (PARTIAL: cần kiểm tra thủ công IME), NFR-05 Maintainability (PARTIAL: 3 cảnh báo deprecation GtkFileChooserNative), NFR-06 Portability (NOT_TESTED trên Linux). |
| **TỔNG CỘNG HỆ THỐNG** | **34** | **29** | **4** | **0** | **1** | **0** | **Tỷ lệ đạt chức năng nghiệp vụ: 29/34 PASS, 4 PARTIAL, 1 NOT_TESTED, 0 FAIL** |

---

## 5. BẢNG KIỂM TRA TÍNH BẤT BIẾN VÀ TOÀN VẸN DỮ LIỆU SẢN XUẤT (data/)

Trước và sau khi biên dịch và chạy kiểm thử, kịch bản [`scratch/verify_data_integrity.ps1`](scratch/verify_data_integrity.ps1) đã tính toán đối chiếu mã băm SHA-256 của toàn bộ 29 tệp trong thư mục `data/`:

- **Tổng số tệp giám sát:** 29 tệp.
- **Số tệp trùng khớp baseline SHA-256:** **26 tệp**.
- **Số tệp thay đổi có kiểm soát hợp lệ (Allowed Changes):** **3 tệp** (đã được ghi nhận tại [`docs/bao_cao/logs/v4/allowed_changes.txt`](docs/bao_cao/logs/v4/allowed_changes.txt)):
  1. `data/PAY/Order/Orders.txt`: Chuẩn hóa định dạng tệp đơn hàng (Commit `b7a01a9`).
  2. `data/PAY/Invoices.txt`: Chuẩn hóa dòng kết thúc hóa đơn (Commit `8ce0751`).
  3. `data/DATA_FORMAT_GUIDE.md`: Tài liệu hướng dẫn đặc tả định dạng dữ liệu (Commit `4196532`).
- **Kiểm tra tính bất biến sau lần chạy kiểm thử V4:** **0 tệp bị sửa đổi (0 vi phạm)**. Bảng đối chiếu trước và sau kiểm thử hoàn toàn đồng nhất (`docs/bao_cao/logs/v4/20261113_2129/integrity_before.csv` và `integrity_after.csv`).
- **Cơ chế cô lập:** Kịch bản runner nạp dữ liệu tạm thời vào thư mục sandbox độc lập (`tests/sandbox/`), bảo vệ dữ liệu trong `data/` không bị thay đổi.

---

## 6. KẾT QUẢ KIỂM THỬ GIAO DIỆN (GUI) VÀ CHECKLIST BỘ GÕ TIẾNG VIỆT

### 6.1. Danh mục ảnh minh họa giao diện GTK4
13 hình ảnh minh họa giao diện GTK4 tại thư mục [`docs/bao_cao/images/v3/`](docs/bao_cao/images/v3/) đã được nhúng vào [`docs/bao_cao/09_mau_man_hinh_va_huong_dan.md`](docs/bao_cao/09_mau_man_hinh_va_huong_dan.md):
- Các hình ảnh này là **ảnh dựng từ mã nguồn** (kết xuất trực tiếp từ các hàm vẽ giao diện thông qua thư viện đồ họa vector Cairo và bộ dàn trang chữ Pango), không phải ảnh chụp cửa sổ desktop hệ điều hành Windows trực tiếp khi đang chạy ứng dụng.
- Phục vụ việc minh họa bố cục (Tailwind slate theme, Card layout, Responsive Grid) và cấu trúc các thành phần điều khiển cho từng vai trò người dùng.

### 6.2. Kiểm tra Bộ gõ Tiếng Việt Win32 Native IME
- **Kiểm thử tự động:** Bài test cấu trúc hook [`tests/test_ime_final_verification.cpp`](tests/test_ime_final_verification.cpp) đã đạt (vượt qua 11 assertions xác nhận không crash context khi khởi tạo GTK4 window và nạp FontSetup).
- **Kiểm thử thủ công:** Đã thiết lập bảng kiểm tra thủ công gồm 9 kịch bản thao tác gõ tiếng Việt Telex/VNI tại [`docs/bao_cao/logs/v4/ime_manual.md`](docs/bao_cao/logs/v4/ime_manual.md) với trạng thái `CHƯA KIỂM THỬ THỦ CÔNG` (dành cho người dùng xác nhận trực tiếp qua bàn phím vật lý trước khi bàn giao đưa vào sử dụng).

---

## 7. BẢNG TỔNG HỢP THỰC NGHIỆM ĐO LƯỜNG HIỆU NĂNG (BENCHMARK V4)

Đo lường trung bình qua 10 lượt chạy độc lập từ tệp nhật ký thực nghiệm [`docs/bao_cao/logs/v4/20261113_2129/bench_v4.csv`](docs/bao_cao/logs/v4/20261113_2129/bench_v4.csv) và báo cáo phân tích [`docs/bao_cao/06_thuc_nghiem_hieu_nang.md`](docs/bao_cao/06_thuc_nghiem_hieu_nang.md):

### Bảng 1: Hiệu năng Tra cứu theo Khóa định danh ID (ID Lookup)

| Quy mô dữ liệu ($N$) | Quét tuần tự `Vector` ($\mu\text{s}$) | Bảng băm `HashTable` ($\mu\text{s}$) | Tăng tốc (Speedup) | Runs | Queries/Run | Đánh giá độ phức tạp |
| :---: | :---: | :---: | :---: | :---: | :---: | :--- |
| **$N = 40$** | $0.1295 \pm 0.0022$ | $0.0083 \pm 0.0001$ | **$15.5\times$** | 10 | 1000 | HashTable nhanh hơn rõ rệt (không chồng lấn sai số), đạt $O(1)$ |
| **$N = 1,000$** | $2.4357 \pm 0.1371$ | $0.0129 \pm 0.0090$ | **$189.5\times$** | 10 | 1000 | HashTable nhanh hơn rõ rệt (không chồng lấn sai số), đạt $O(1)$ |
| **$N = 10,000$** | $24.1126 \pm 1.3425$ | $0.0249 \pm 0.0243$ | **$969.2\times$** | 10 | 1000 | HashTable nhanh hơn rõ rệt (không chồng lấn sai số), đạt $O(1)$ |
| **$N = 100,000$** | $763.8536 \pm 58.1272$ | $0.0254 \pm 0.0320$ | **$30,096.7\times$** | 10 | 1000 | HashTable nhanh hơn rõ rệt (không chồng lấn sai số), đạt $O(1)$ |


### Bảng 2: Hiệu năng Lọc theo Khoảng giá (Price Range Query)

| Quy mô ($N$) | Dải giá | Phần tử $K$ | Tỷ lệ $K/N$ | `Vector` Scan ($\mu\text{s}$) | `BST` findRange ($\mu\text{s}$) | Tỷ lệ BST/Vector | Chồng lấn sai số | Nhận xét hiệu năng |
| :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :--- |
| $N = 40$ | 1% | 0 | 0.0% | $0.21 \pm 0.01$ | $0.34 \pm 0.11$ | 1.65 | Không chồng lấn | Vector ưu thế nhờ L1/L2 Cache Locality (Vector nhanh hơn $1.65\times$) |
| $N = 40$ | 10% | 3 | 7.5% | $0.22 \pm 0.02$ | $0.27 \pm 0.04$ | 1.19 | Có chồng lấn | Không đủ bằng chứng để kết luận cấu trúc nào nhanh hơn (Vector nhanh hơn $1.19\times$, sai số giao thoa) |
| $N = 40$ | 24% | 10 | 25.0% | $0.90 \pm 0.05$ | $0.96 \pm 0.03$ | 1.06 | Có chồng lấn | Không đủ bằng chứng để kết luận cấu trúc nào nhanh hơn (Vector nhanh hơn $1.06\times$, sai số giao thoa) |
| $N = 40$ | 50% | 25 | 62.5% | $2.08 \pm 0.08$ | $2.27 \pm 0.16$ | 1.09 | Có chồng lấn | Không đủ bằng chứng để kết luận cấu trúc nào nhanh hơn (Vector nhanh hơn $1.09\times$, sai số giao thoa) |
| $N = 1,000$ | 1% | 11 | 1.1% | $1.46 \pm 0.05$ | $0.93 \pm 0.02$ | 0.64 | Không chồng lấn | BST ưu thế (BST nhanh hơn $1.57\times$) |
| $N = 1,000$ | 10% | 96 | 9.6% | $9.10 \pm 0.23$ | $10.30 \pm 1.18$ | 1.13 | Có chồng lấn | Không đủ bằng chứng để kết luận cấu trúc nào nhanh hơn (Vector nhanh hơn $1.13\times$, sai số giao thoa) |
| $N = 1,000$ | 24% | 234 | 23.4% | $20.99 \pm 2.48$ | $23.27 \pm 3.14$ | 1.11 | Có chồng lấn | Không đủ bằng chứng để kết luận cấu trúc nào nhanh hơn (Vector nhanh hơn $1.11\times$, sai số giao thoa) |
| $N = 1,000$ | 50% | 502 | 50.2% | $42.97 \pm 2.36$ | $44.95 \pm 2.81$ | 1.05 | Có chồng lấn | Không đủ bằng chứng để kết luận cấu trúc nào nhanh hơn (Vector nhanh hơn $1.05\times$, sai số giao thoa) |
| $N = 10,000$ | 1% | 104 | 1.0% | $43.61 \pm 6.72$ | $10.66 \pm 1.14$ | 0.24 | Không chồng lấn | BST ưu thế (BST nhanh hơn $4.09\times$) |
| $N = 10,000$ | 10% | 1,016 | 10.2% | $151.07 \pm 16.52$ | $107.05 \pm 8.14$ | 0.71 | Không chồng lấn | BST ưu thế (BST nhanh hơn $1.41\times$) |
| $N = 10,000$ | 24% | 2,420 | 24.2% | $398.86 \pm 51.04$ | $403.60 \pm 74.85$ | 1.01 | Có chồng lấn | Không đủ bằng chứng để kết luận cấu trúc nào nhanh hơn (Vector nhanh hơn $1.01\times$, sai số giao thoa) |
| $N = 10,000$ | 50% | 5,025 | 50.2% | $1378.15 \pm 200.28$ | $1361.47 \pm 126.56$ | 0.99 | Có chồng lấn | Không đủ bằng chứng để kết luận cấu trúc nào nhanh hơn (BST nhanh hơn $1.01\times$, sai số giao thoa) |
| $N = 100,000$ | 1% | 1,022 | 1.0% | $995.50 \pm 92.37$ | $87.76 \pm 2.41$ | 0.09 | Không chồng lấn | BST ưu thế (BST nhanh hơn $11.34\times$) |
| $N = 100,000$ | 10% | 9,927 | 9.9% | $4325.26 \pm 579.29$ | $4159.19 \pm 79.79$ | 0.96 | Có chồng lấn | Không đủ bằng chứng để kết luận cấu trúc nào nhanh hơn (BST nhanh hơn $1.04\times$, sai số giao thoa) |
| $N = 100,000$ | 24% | 24,035 | 24.0% | $7601.23 \pm 227.79$ | $9692.21 \pm 371.52$ | 1.28 | Không chồng lấn | Vector ưu thế nhờ L1/L2 Cache Locality (Vector nhanh hơn $1.28\times$) |
| $N = 100,000$ | 50% | 49,828 | 49.8% | $14003.77 \pm 149.95$ | $20277.09 \pm 1293.03$ | 1.45 | Không chồng lấn | Vector ưu thế nhờ L1/L2 Cache Locality (Vector nhanh hơn $1.45\times$) |


### Bảng 3: Thử nghiệm Hiện tượng Thoái hóa Cây nhị phân tìm kiếm (Degenerate BST Case)

| Quy mô ($N$) | Cây ngẫu nhiên (Balanced) ($\mu\text{s}$) | Cây suy biến (Degenerate) ($\mu\text{s}$) | Mức độ chậm hơn | Chồng lấn sai số | Kết luận thực nghiệm |
| :---: | :---: | :---: | :---: | :---: | :--- |
| **$N = 1,000$** | $0.0433 \pm 0.0040$ | $1.2556 \pm 0.0555$ | **$29.0\times$** | Không chồng lấn | Thoái hóa thành DSLK đơn $O(N)$ rõ rệt |
| **$N = 5,000$** | $0.0708 \pm 0.0107$ | $8.2266 \pm 0.2157$ | **$116.1\times$** | Không chồng lấn | Thoái hóa thành DSLK đơn $O(N)$ rõ rệt |


### Bảng 4: Hiệu năng Chèn phần tử mới (Insertion per element)

| Quy mô ($N$) | `Vector::push_back` ($\mu\text{s}$/item) | `BST::insert` ($\mu\text{s}$/item) | Runs | Items/Run | Chồng lấn sai số | Kết luận so sánh |
| :---: | :---: | :---: | :---: | :---: | :---: | :--- |
| **$N = 40$** | $0.1123 \pm 0.0375$ | $0.0940 \pm 0.0469$ | 10 | 40 | Có chồng lấn | Khoảng sai số chồng lấn, không đủ bằng chứng kết luận cấu trúc nào nhanh hơn |
| **$N = 1,000$** | $0.0782 \pm 0.0301$ | $0.1210 \pm 0.0249$ | 10 | 1000 | Có chồng lấn | Khoảng sai số chồng lấn, không đủ bằng chứng kết luận cấu trúc nào nhanh hơn |
| **$N = 10,000$** | $0.2155 \pm 0.0240$ | $0.2309 \pm 0.0272$ | 10 | 10000 | Có chồng lấn | Khoảng sai số chồng lấn, không đủ bằng chứng kết luận cấu trúc nào nhanh hơn |
| **$N = 100,000$** | $0.2254 \pm 0.0052$ | $0.6469 \pm 0.0068$ | 10 | 100000 | Không chồng lấn | Vector nhanh hơn $2.87\times$ ($O(1)$ amortized vs $O(\log N)$) |

### Tóm tắt các phát hiện thực nghiệm V4:
1. **Tra cứu theo ID:** Cấu trúc `HashTable` thể hiện độ phức tạp thời gian hằng số $O(1)$ với thời gian truy vấn trung bình từ $0.0083\ \mu\text{s}$ ($N=40$) đến $0.0254\ \mu\text{s}$ ($N=100.000$). Tại $N=100.000$, bảng băm nhanh hơn duyệt tuần tự `Vector` khoảng **$30.096,7\times$** ($763.85 \pm 58.13\ \mu\text{s}$ so với $0.0254 \pm 0.0320\ \mu\text{s}$, không chồng lấn sai số).
2. **Lọc theo khoảng giá & Điểm giao cắt (Crossover Point):**
   - Không tồn tại một tỷ lệ giao cắt cố định chung cho mọi quy mô $N$.
   - Tại $N=40$: `Vector` có xu hướng nhanh hơn hoặc tương đương `BST` do tập dữ liệu nhỏ nằm hoàn toàn trong L1 Cache.
   - Tại $N=1.000$: Điểm giao cắt nằm giữa $1\%$ và $10\%$.
   - Tại $N=10.000$: Điểm giao cắt nằm gần $24\%$.
   - Tại $N=100.000$: Tại dải $1\%$, `BST` nhanh hơn **$11.34\times$** ($87.76\ \mu\text{s}$ vs $995.50\ \mu\text{s}$, không chồng lấn); khi dải giá mở rộng lên $24\%$ và $50\%$, `Vector` nhanh hơn `BST` từ $1.28\times$ đến $1.45\times$ nhờ tính địa phương bộ nhớ (Spatial Locality) và prefetching của vi xử lý.
   - Khi các khoảng sai số (Mean $\pm$ StdDev) chồng lấn, kết quả được đánh giá là không đủ bằng chứng để khẳng định cấu trúc nào vượt trội hơn.
3. **Thoái hóa cây nhị phân:** Khi chèn dãy tăng dần, cây `BST` suy biến thành danh sách liên kết đơn $O(N)$, thời gian tra cứu chậm hơn **$29.0\times$** ở $N=1.000$ và **$116.1\times$** ở $N=5.000$ (không chồng lấn sai số).
4. **Thao tác chèn:** Tại $N=40, 1.000, 10.000$, khoảng sai số giữa `Vector::push_back` và `BST::insert` chồng lấn; chỉ tại $N=100.000$, `Vector` mới thể hiện ưu thế vượt trội ($0.2254 \pm 0.0052\ \mu\text{s}$ vs $0.6469 \pm 0.0068\ \mu\text{s}$, nhanh hơn **$2.87\times$**, không chồng lấn).

---

## 8. DANH SÁCH LỖI ĐÃ SỬA VÀ QUYẾT ĐỊNH ĐẶC TẢ NGHIỆP VỤ

### 8.1. Các lỗi mã nguồn cốt lõi đã xử lý
1. **Cô lập giỏ hàng đa phiên (`MockDataStore`):** Thay thế biến toàn cục đơn lẻ bằng bảng băm `userCarts[customerId]`. Khách hàng đăng xuất không còn rò rỉ giỏ hàng cho tài khoản khác.
2. **Ghi đĩa bền vững đơn hàng online (`OrderController`):** Tích hợp giao dịch `FileTransaction` vào luồng `COMPLETED`, trừ tồn kho thực tế trên đĩa cứng và cộng điểm thưởng bền vững vào `Customers.txt`.
3. **Phân quyền nghiêm ngặt cấp Controller (`AppControllerSupport`):** Bổ sung các macro RBAC chặn tài khoản khách hàng gọi trái phép các hàm báo cáo doanh thu, lương nhân sự và danh sách nhà cung cấp.
4. **Bảo mật mật khẩu tiêu chuẩn:** Loại bỏ mật khẩu dạng văn bản rõ; áp dụng chuẩn OpenSSL PBKDF2-HMAC-SHA256 (600.000 vòng lặp, salt 16 bytes ngẫu nhiên).
5. **Đồng hồ mô phỏng bất biến khi đọc (`RealTimeManager`):** Loại bỏ lệnh tự động lưu file trong constructor; chỉ ghi đĩa khi người quản trị thực hiện thao tác chỉnh giờ rõ ràng.
6. **Xử lý xung đột ghi tệp Win32 Error 5 (`FileHelper`):** Thêm cơ chế xóa cờ Read-only và vòng lặp thử lại 5 lần (Retry Loop) chống lỗi khóa tệp tạm thời trên Windows.

### 8.2. Quyết định đối với các trường hợp đặc tả nghiệp vụ
1. **Giá bán nhỏ hơn giá nhập (Selling Price < Import Price):** **Cho phép hợp lệ**. Phục vụ nghiệp vụ bán hàng xả kho (Clearance Sale) hoặc thanh lý sản phẩm lỗi mốt. Ghi nhận lợi nhuận âm chuẩn xác trên báo cáo tài chính.
2. **Bảo vệ tài khoản quản trị (Admin Self-Deletion):** **Chặn xóa**. Không cho phép tài khoản Admin tự xóa chính mình đang đăng nhập và chặn xóa nhân sự đang được tham chiếu trong hóa đơn bán lẻ hoặc phiếu nhập kho.
3. **Suy diễn trạng thái thanh toán (Payment Status):** **Suy diễn động trên ViewModel**. Giao dịch chuyển khoản ngân hàng (`BANKING`) hoặc ví điện tử (`MOMO`) được xác định là `PAID`; giao dịch tiền mặt thu hộ (`COD`) chuyển sang `PAID` khi đơn hàng hoàn tất.

---

## 9. ĐÁNH GIÁ MỨC ĐỘ SẴN SÀNG TRIỂN KHAI (3 CẤP ĐỘ)

| Cấp độ triển khai | Đánh giá mức độ | Nhận định kỹ thuật và Bằng chứng |
| :--- | :---: | :--- |
| **CẤP ĐỘ 1: BẢO VỆ ĐỒ ÁN ĐẠI HỌC (ACADEMIC DEFENSE)** | **SẴN SÀNG CÓ ĐIỀU KIỆN (READY WITH TECHNICAL CONDITIONS)** | • Tự cài đặt các cấu trúc dữ liệu cốt lõi (`Vector`, `HashTable`, `BST`, `LinkedList`), không phụ thuộc container STL cho tầng nghiệp vụ.<br>• Kiến trúc 6 tầng, tuân thủ Rule-of-5 cho toàn bộ container tự viết.<br>• 26 test suites tự động đạt 26/26 PASS (1.088 static assertions trong runner suites, 1.133 assertions trên 31 file test).<br>• Dữ liệu sản xuất trong `data/` bất biến qua quá trình kiểm thử (0 tệp bị sửa đổi ngoài ý muốn).<br>• *Điều kiện áp dụng:* Ứng dụng chạy trên môi trường Windows x64 với MinGW-w64 GCC và thư viện GTK4 4.24.0; cần kiểm tra thủ công bộ gõ tiếng Việt Native IME theo checklist trước buổi bảo vệ. |
| **CẤP ĐỘ 2: VẬN HÀNH THỰC TẾ ĐƠN MÁY (SINGLE-MACHINE USE)** | **SẴN SÀNG CÓ ĐIỀU KIỆN (READY WITH CONDITIONS)** | • Phù hợp cho 1 cửa hàng bán lẻ độc lập vận hành trên 1 máy tính thu ngân duy nhất.<br>• Cơ chế khóa tệp `AppLock` (.app.lock) ngăn chặn việc mở trùng tiến trình.<br>• Giao dịch 2 pha (2PC) và phục hồi sau sự cố (`recoverPendingTransactions`) bảo vệ tính toàn vẹn dữ liệu khi mất điện đột ngột.<br>• *Điều kiện:* Cần kích hoạt tác vụ sao lưu định kỳ thư mục `data/` qua tiện ích `--backup` và hoàn thành kiểm tra thủ công bộ gõ tiếng Việt. |
| **CẤP ĐỘ 3: DOANH NGHIỆP CHUỖI PHÂN TÁN (COMMERCIAL ENTERPRISE)** | **CHƯA ĐỦ ĐIỀU KIỆN (NOT READY)** | • Hệ thống lưu trữ tệp phẳng `.txt` không hỗ trợ khóa mức dòng (Row-level Locking) và có chi phí đọc tuần tự lớn khi dữ liệu mở rộng hàng trăm ngàn bản ghi.<br>• Chưa có máy chủ dịch vụ mạng (REST API Server) để kết nối đồng thời nhiều máy trạm thu ngân và kho hàng phân tán giữa các chi nhánh.<br>• Cần chuyển đổi sang hệ quản trị cơ sở dữ liệu quan hệ (PostgreSQL / MySQL) và kiến trúc Client - Server trước khi vận hành quy mô chuỗi doanh nghiệp. |

---

## 10. CÁC HẠN CHẾ KỸ THUẬT VÀ LỘ TRÌNH NÂNG CẤP

1. **Cấu trúc Cây nhị phân tìm kiếm `BST`:** Cần nâng cấp lên **Cây Đỏ - Đen (Red-Black Tree)** hoặc **Cây AVL** để khắc phục hiện tượng suy biến $O(N)$ khi nạp dữ liệu có thứ tự tăng dần.
2. **Chỉ mục truy xuất tệp lớn:** Xây dựng tệp chỉ mục phụ trợ (B-Tree File Indexing) hoặc chuyển sang định dạng tệp nhị phân có kích thước bản ghi cố định (Fixed-length Binary Record).
3. **Thuế giá trị gia tăng (VAT):** Tách cấu hình thuế suất VAT trong `StoreSettings.txt` và thể hiện thành dòng chi tiết độc lập trên hóa đơn thanh toán.
4. **Kiến trúc mạng phân tán:** Bổ sung tầng giao tiếp mạng TCP Socket / REST API để mở rộng thành mô hình Client - Server phục vụ chuỗi bán lẻ.
5. **Kiểm thử trên nền tảng Linux:** Cần thiết lập môi trường Linux chuẩn (Ubuntu 22.04 LTS / Fedora) để biên dịch và kiểm chứng độ tương thích đa nền tảng độc lập với Windows.

---

## 11. HƯỚNG DẪN TRIỂN KHAI VÀ VẬN HÀNH DỰ ÁN

Tất cả các lệnh vận hành dưới đây được thực hiện từ thư mục gốc của dự án (`$PROJECT_ROOT`):

### 11.1. Cài đặt môi trường (Chỉ thực hiện lần đầu trên Windows)
Cài đặt MSYS2 UCRT64 và các gói phụ thuộc:
```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-make \
                  mingw-w64-ucrt-x86_64-gtk4 mingw-w64-ucrt-x86_64-pkgconf \
                  mingw-w64-ucrt-x86_64-fontconfig mingw-w64-ucrt-x86_64-adwaita-icon-theme \
                  mingw-w64-ucrt-x86_64-openssl
```

### 11.2. Biên dịch và Khởi chạy ứng dụng
```bash
# 1. Biên dịch ứng dụng sản xuất
mingw32-make clean; mingw32-make -j4

# 2. Khởi chạy ứng dụng trực tiếp
./pbl2_gtk4.exe
```

### 11.3. Thực thi Bộ kiểm thử tự động
```powershell
# Chạy toàn bộ 26 bộ kiểm thử trong môi trường sandbox cô lập
powershell -ExecutionPolicy Bypass -File scratch/run_all_tests.ps1

# Đối soát tính bất biến của dữ liệu sản xuất
powershell -ExecutionPolicy Bypass -File scratch/verify_data_integrity.ps1
```

### 11.4. Quy trình Sao lưu và Phục hồi dữ liệu
```bash
# 1. Thực hiện sao lưu dữ liệu kèm mã băm SHA-256
./pbl2_gtk4.exe --backup backup_archive.pbl2

# 2. Kiểm tra tính toàn vẹn của tệp sao lưu
./pbl2_gtk4.exe --verify-backup backup_archive.pbl2
```
