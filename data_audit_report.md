# Báo cáo Đối chiếu, Sửa lỗi & Bổ sung Dữ liệu (PBL2)

Tài liệu ghi nhận toàn bộ sai lệch dữ liệu thực tế đã phát hiện và sửa chữa (Bước 2), dữ liệu cào thực tế từ GSMArena (Bước 1), và dữ liệu sinh bổ sung nhất quán (Bước 3).

## 1. Các mục dữ liệu cũ sai sự thật đã sửa (Bước 2)

| Mã / Phạm vi | Tệp | Giá trị cũ | Giá trị mới | Lý do sửa | Nguồn đối chiếu |
|---|---|---|---|---|---|
| `PHN-000101`, `108..110` | `Device/Thongsokythuat.txt` | Kích thước `158.16 x 4.93 x 8.58mm` | `158.16 x 74.93 x 8.44 mm` | Thiếu chữ số `7` ở chiều rộng (4.93mm là bất khả thi) | GSMArena (`oppo_reno16_f_5g-14751.php`) & DeviceSpecifications |
| `PHN-000101`, `108..110` | `Device/Thongsokythuat.txt` | `Dimensity 7300-Enegy`, `AGC DT Stat D+` | `MediaTek Dimensity 7300-Energy 5G`, `AGC DT-Star D+` | Lỗi chính tả tên chip và kính bảo vệ | GSMArena (`oppo_reno16_f_5g-14751.php`) |
| `PHN-000101`, `108..110` | `Device/Thongsokythuat.txt` & `Products.txt` | `Bảo mật: Mở khoá vân tay cạnh viền`; OS `Android - ColorOS 16` | `Mở khóa vân tay quang học dưới màn hình`; OS `Android 16 - ColorOS 16` | Reno 16F 5G dùng vân tay quang học dưới màn hình và chạy Android 16 | GSMArena (`oppo_reno16_f_5g-14751.php`) |
| `PHN-000109`, `PHN-000110` | `Device/Thongsokythuat.txt` | `Dung lượng(ROM): 256 GB` | `Bộ nhớ trong (ROM): 128 GB` | Hai mã này là phiên bản 128GB trong `Products.txt` | `data/Device/Products.txt` & GSMArena |
| `PHN-000105`, `128..133` | `Device/Products.txt` & `Thongsokythuat.txt` | Pin `3227mAh` | `3240mAh` | `3227mAh` là sai dung lượng pin của iPhone 13 (bản tiêu chuẩn là 3240 mAh) | GSMArena (`apple_iphone_13-11103.php`) & EveryMac |
| `PHN-000114..118`, `122..124`, `126..127`, `131..133`, `136..137`, `139..140` | `Device/Thongsokythuat.txt` | Sao chép nhầm dung lượng/tên bản thấp (vd: bản 512GB/1TB vẫn ghi `256GB`) và chỉ có 4 dòng sơ sài | Chuẩn hóa đầy đủ 22 trường thông số thực khớp đúng từng dung lượng & màu sắc | Dữ liệu cũ copy-paste sai biến thể | GSMArena (các trang thông số từng dòng máy) |
| `PHN-000101`, `108..110` | `Device/Products.txt`, `ProductDescriptions.txt`, `ProductMarketing.txt`, `StockReceipts.txt`, `warranty/Warranties.txt` | Màu `Cam Hổ Phách`, `Xanh Olive` | `Trắng`, `Tím` | Hai tên màu cũ không tồn tại ở dòng Oppo Reno 16F 5G (máy chỉ có Trắng/Tím/Tím nhạt thực tế); chuẩn hóa để ảnh thực khớp tên màu | GSMArena (`oppo_reno16_f_5g-14751.php`) & TheGioiDiDong |
| `PHN-000103..107`, `119..140` | `Device/ProductImage.txt` | Gán nhầm ảnh `oppo_reno_16_f_5g_bac.png` cho Samsung/Xiaomi/Find X7 Ultra và `iphone_15_pro_max_256gb.png` cho iPhone 13 | Tải ảnh thật từng dòng máy **và từng biến thể màu sắc** về `Device/productImages/PHN-0001xx.<jpg|png>` và gán đúng từng SKU | Ảnh hiển thị sai sản phẩm và chưa phân biệt ảnh riêng cho từng màu | GSMArena, CellphoneS, TheGioiDiDong |
| `PHN-000101` (`CUS-000001`) | `Device/ProductReviews.txt` | Tên `Nguyen Van B` không dấu; bình luận ghi `Sạc 45W` | Tên `Nguyễn Văn B`; sửa thành `Sạc nhanh SuperVOOC 80W` | Không nhất quán tên và sai công suất sạc kèm máy (80W) | `Thongsokythuat.txt` & GSMArena |
| `PHN-000107` | `Device/Products.txt` & `StockReceipts.txt` | Tồn `8` dù nhập 15 - xuất 8 = 7 | Khớp tồn kho `= Tổng nhập - Tổng xuất (status 1..5)` và bổ sung phiếu nhập cho `PHN-000108..172` | Lệch tồn kho -1 đơn vị và thiếu phiếu nhập cho 33 SKU cũ | Đối soát `StockReceipts.txt` & `Orders.txt` |
| `WAR-000001..000003` | `warranty/Warranties.txt` | IMEI `863456051234561..3` sai chữ số kiểm tra Luhn | Chuẩn hóa chữ số kiểm tra cuối theo chuẩn Luhn 15 số (không đổi 14 số đầu/dòng máy) | Đảm bảo toàn bộ IMEI trong hệ thống hợp lệ chuẩn Luhn | Chuẩn GSMA / Luhn IMEI |

## 2. Quy mô dữ liệu sau khi bổ sung

- **Sản phẩm**: 72 SKU (`PHN-000101..PHN-000172`) thuộc 15 dòng máy từ Apple, Samsung, Oppo, Xiaomi, Vivo; đủ ảnh thực tế tại `data/Device/productImages/PHN-0001xx.jpg`.
- **Nhà cung cấp**: 7 NCC (`SUP-000001..SUP-000007`), ánh xạ đầy đủ trong `SupplierProducts.txt`.
- **Nhân viên**: 10 tài khoản (`EMP-000001..EMP-000010`: 2 Admin, 5 Sales, 3 Warehouse).
- **Khách hàng**: 35 tài khoản (`CUS-000001..CUS-000035`).
- **Phiếu nhập kho**: 21 phiếu (`IMP-...`).
- **Đơn hàng / Hóa đơn**: 50 đơn hàng (đủ 7 trạng thái `0..6`) và 34 hóa đơn khớp 1-1 các đơn `COMPLETED`, áp dụng giảm giá trước rồi VAT 8%.
- **Đánh giá / Yêu cầu bảo hành / IMEI bảo hành**: 27 đánh giá, 10 yêu cầu bảo hành (`WREQ-...`), 39 hồ sơ IMEI (`WAR-...`).

## 3. Tài khoản kiểm thử (giữ nguyên toàn bộ tài khoản demo cũ)

### Tài khoản demo gốc (khớp Quick-Fill trên LoginScreen)
- **Admin**: `admin.demo` / `DemoOnly-Admin-2026` (hoặc SĐT `0900000001`)
- **Sales**: `sales.demo` / `DemoOnly-Sales-2026` (hoặc SĐT `0987654321`)
- **Warehouse**: `warehouse.demo` / `DemoOnly-Warehouse-2026` (hoặc SĐT `0935123456`)
- **Customer**: `customer001.demo` / `DemoOnly-Customer-001` (hoặc SĐT `0912345678`)

### Tài khoản bổ sung mẫu theo từng vai trò
- **Admin mới**: `hung.admin` / `StoreAdmin@2026` (`0905234567`)
- **Sales mới**: `vy.sales` / `StoreSales@2026` (`0934812345`)
- **Warehouse mới**: `thinh.wh` / `StoreWh@2026` (`0906778899`)
- **Customer mới**: `phan.gia.bao` / `Customer@2026` (`0905312456`)

## 4. Bản đồ ảnh riêng theo từng biến thể màu (43 cặp dòng máy × màu sắc / 72 SKU)

Mỗi cặp `(dòng máy, màu sắc)` sử dụng ảnh sản phẩm thực tế khớp đúng mẫu máy và đúng màu từ **GSMArena**, **TheGioiDiDong**, **CellphoneS**; các phiên bản dung lượng khác nhau cùng dòng và cùng màu dùng chung ảnh đại diện của màu đó.

| STT | Dòng máy | Màu sắc | Các mã SKU | Tên tệp ảnh | Nguồn |
|---:|---|---|---|---|---|
| 1 | Oppo Reno 16F 5G | Trắng | `PHN-000101`, `109` | `Device/productImages/PHN-000101.jpg` | TheGioiDiDong |
| 2 | Oppo Reno 16F 5G | Tím | `PHN-000108`, `110` | `Device/productImages/PHN-000108.jpg` | TheGioiDiDong |
| 3 | iPhone 15 Pro Max | Titan Tự Nhiên | `PHN-000102`, `114`, `117` | `Device/productImages/PHN-000102.jpg` | CellphoneS |
| 4 | iPhone 15 Pro Max | Titan Xanh | `PHN-000111`, `115` | `Device/productImages/PHN-000111.jpg` | CellphoneS |
| 5 | iPhone 15 Pro Max | Titan Đen | `PHN-000112`, `116`, `118` | `Device/productImages/PHN-000112.jpg` | CellphoneS |
| 6 | iPhone 15 Pro Max | Titan Trắng | `PHN-000113` | `Device/productImages/PHN-000113.jpg` | CellphoneS |
| 7 | Samsung Galaxy S24 Ultra | Xám Titan | `PHN-000103`, `122`, `124` | `Device/productImages/PHN-000103.png` | CellphoneS |
| 8 | Samsung Galaxy S24 Ultra | Đen Titan | `PHN-000119`, `123` | `Device/productImages/PHN-000119.png` | CellphoneS |
| 9 | Samsung Galaxy S24 Ultra | Tím Titan | `PHN-000120` | `Device/productImages/PHN-000120.png` | CellphoneS |
| 10 | Samsung Galaxy S24 Ultra | Vàng Titan | `PHN-000121` | `Device/productImages/PHN-000121.png` | CellphoneS |
| 11 | Xiaomi 14 Ultra | Đen | `PHN-000104`, `126` | `Device/productImages/PHN-000104.jpg` | CellphoneS |
| 12 | Xiaomi 14 Ultra | Trắng | `PHN-000125`, `127` | `Device/productImages/PHN-000125.jpg` | CellphoneS |
| 13 | iPhone 13 | Xanh Midnight | `PHN-000105`, `131` | `Device/productImages/PHN-000105.jpg` | TheGioiDiDong |
| 14 | iPhone 13 | Hồng | `PHN-000128`, `132` | `Device/productImages/PHN-000128.jpg` | GSMArena |
| 15 | iPhone 13 | Trắng Ánh Sao | `PHN-000129`, `133` | `Device/productImages/PHN-000129.jpg` | TheGioiDiDong |
| 16 | iPhone 13 | Xanh Lá | `PHN-000130` | `Device/productImages/PHN-000130.jpg` | GSMArena |
| 17 | Samsung Galaxy A55 5G | Xanh Iceblue | `PHN-000106`, `136` | `Device/productImages/PHN-000106.png` | CellphoneS |
| 18 | Samsung Galaxy A55 5G | Tím Lilac | `PHN-000134`, `137` | `Device/productImages/PHN-000134.png` | CellphoneS |
| 19 | Samsung Galaxy A55 5G | Xanh Navy | `PHN-000135` | `Device/productImages/PHN-000135.png` | CellphoneS |
| 20 | Oppo Find X7 Ultra | Nâu Da | `PHN-000107`, `139` | `Device/productImages/PHN-000107.jpg` | GSMArena |
| 21 | Oppo Find X7 Ultra | Đen | `PHN-000138`, `140` | `Device/productImages/PHN-000138.jpg` | GSMArena |
| 22 | iPhone 16 Pro Max | Titan Sa Mạc | `PHN-000141`, `144` | `Device/productImages/PHN-000141.jpg` | TheGioiDiDong |
| 23 | iPhone 16 Pro Max | Titan Đen | `PHN-000142` | `Device/productImages/PHN-000142.jpg` | TheGioiDiDong |
| 24 | iPhone 16 Pro Max | Titan Tự Nhiên | `PHN-000143` | `Device/productImages/PHN-000143.jpg` | TheGioiDiDong |
| 25 | iPhone 16 | Xanh Lưu Ly | `PHN-000145`, `148` | `Device/productImages/PHN-000145.jpg` | TheGioiDiDong |
| 26 | iPhone 16 | Đen | `PHN-000146` | `Device/productImages/PHN-000146.jpg` | TheGioiDiDong |
| 27 | iPhone 16 | Hồng | `PHN-000147` | `Device/productImages/PHN-000147.jpg` | TheGioiDiDong |
| 28 | Samsung Galaxy S25 Ultra | Xám Titan | `PHN-000149`, `152` | `Device/productImages/PHN-000149.jpg` | TheGioiDiDong |
| 29 | Samsung Galaxy S25 Ultra | Đen Titan | `PHN-000150` | `Device/productImages/PHN-000150.jpg` | TheGioiDiDong |
| 30 | Samsung Galaxy S25 Ultra | Xanh Titan Bạc | `PHN-000151` | `Device/productImages/PHN-000151.jpg` | TheGioiDiDong |
| 31 | Samsung Galaxy A56 5G | Xám Graphite | `PHN-000153`, `156` | `Device/productImages/PHN-000153.png` | CellphoneS |
| 32 | Samsung Galaxy A56 5G | Xanh Olive | `PHN-000154` | `Device/productImages/PHN-000154.png` | CellphoneS |
| 33 | Samsung Galaxy A56 5G | Hồng | `PHN-000155` | `Device/productImages/PHN-000155.jpg` | CellphoneS |
| 34 | Xiaomi 15 | Đen | `PHN-000157`, `160` | `Device/productImages/PHN-000157.png` | CellphoneS |
| 35 | Xiaomi 15 | Trắng | `PHN-000158` | `Device/productImages/PHN-000158.png` | CellphoneS |
| 36 | Xiaomi 15 | Xanh Bạc Hà | `PHN-000159` | `Device/productImages/PHN-000159.png` | CellphoneS |
| 37 | Xiaomi Redmi Note 14 Pro 5G | Đen Bán Dạ | `PHN-000161`, `164` | `Device/productImages/PHN-000161.jpg` | TheGioiDiDong |
| 38 | Xiaomi Redmi Note 14 Pro 5G | Tím Oải Hương | `PHN-000162` | `Device/productImages/PHN-000162.jpg` | TheGioiDiDong |
| 39 | Xiaomi Redmi Note 14 Pro 5G | Xanh San Hô | `PHN-000163` | `Device/productImages/PHN-000163.jpg` | TheGioiDiDong |
| 40 | Vivo V40 5G | Tím Tinh Vân | `PHN-000165`, `167` | `Device/productImages/PHN-000165.jpg` | GSMArena |
| 41 | Vivo V40 5G | Bạc Ánh Trăng | `PHN-000166`, `168` | `Device/productImages/PHN-000166.jpg` | TheGioiDiDong |
| 42 | Oppo Reno 14 5G | Trắng Ngọc Trai | `PHN-000169`, `171` | `Device/productImages/PHN-000169.jpg` | CellphoneS |
| 43 | Oppo Reno 14 5G | Xanh Lục Bảo | `PHN-000170`, `172` | `Device/productImages/PHN-000170.jpg` | CellphoneS |
