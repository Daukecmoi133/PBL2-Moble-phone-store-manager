# Data dictionary - Phone Store PBL2

Tai lieu nay mo ta cac file mau trong `data/`, schema ma code hien tai dang doc,
cac quan he giua du lieu va nhung gioi han can biet khi nhap them du lieu.

> **Day la du lieu DEMO tong hop.** Ten, so dien thoai, ma so thue, dia chi va
> giao dich chi phuc vu hoc tap/kiem thu; khong dung lam du lieu khach hang hay
> giao dich that. Tai khoan va mat khau duoi day la credential demo (mat khau da bam PBKDF2-HMAC-SHA256),
> khong dung lai o bat ky he thong nao khac.

## 1. Quy tac chung khi nhap file

- Cac file bang co header theo schema cua tung entity. Khi doc, he thong tu dong
  loai bo UTF-8 BOM neu co (`StringHelper::stripUtf8Bom`) va kiem chung qua
  `SchemaHelper::inspectFirstLine()`: chap nhan header hien hanh/header legacy,
  canh bao va van doc dong 1 nhu du lieu neu file mat header, hoac canh bao va
  bo qua header khong nhan dang.
- `DataMigrator::CURRENT_SCHEMA_VERSION` la 3. Checkout hien tai van ghi
  `schema_version|2` trong `system/StoreSettings.txt`; app thong thuong doc tuong
  thich va thong bao can chay migrate, khong tu dong rewrite data. Chay
  `pbl2_gtk4.exe --migrate` de migrate v2 len v3; sao luu va kiem tra data truoc
  khi chay tren data can bao toan.
- Text chinh la UTF-8. Moi dong la mot ban ghi; khong chen dong mo ta vao file
  du lieu co repository doc.
- Cac cot cap mot tach bang `|`; cac detail tach bang `;`; cac truong detail
  tach bang `,`. Toan bo model/repository su dung **`TextCodec` (escape 2 cap +
  1 bo giai ma `unescape()` + `splitFields()` giu truong rong cuoi dong)**:
  - Cap cot (`escapeField`): `\` -> `\\`, `|` -> `\p`, `\n` -> `\n`, `\r` -> `\r`.
  - Cap danh sach con (`escapeSubField`, vd: chi tiet don/hoa don/phieu nhap, danh
    sach mau marketing): escape them `;` -> `\s` va `,` -> `\c`.
- Gia tien luu la so nguyen VND thong qua `StringHelper::formatMoneyDisk()`
  (lam tron `llround`), khong co dau cham hang nghin hay duoi `.000000` (vd: `14000000`).
  Khi doc, `StringHelper::parsePrice()` chap nhan ca dinh dang v1 co dau cham hang
  nghin, giu nguyen dau am `-` va phan biet dau cham thap phan hop le.
- So luong, enum code va diem la so nguyen. Quantity trong san pham khong am;
  quantity trong order/receipt detail phai lon hon 0.
- Ngay gio su dung chuan `DD/MM/YYYY HH:MM:SS` (ap dung thong nhat cho ca
  `realTime.txt` va `Device/ProductReviews.txt`); ngay voucher su dung `DD/MM/YYYY`.
  `DateTime::tryParse()` / `tryParseDate()` kiem tra nghiem ngat ngay hop le theo
  lich (bao gom nam nhuan) va gio `00..23:00..59:00..59`, van doc tuong thich nguoc
  `YYYY-MM-DD[ HH:MM[:SS]]`; neu sai dinh dang tra ve moc khong hop le (`isValid() == false`).
- ID phai duy nhat trong tung loai thuc the. Khong dung lai ID da ton tai.
- ID dung tien to viet hoa va so thu tu 6 chu so: `ACC`, `CUS`, `EMP`, `PHN`,
  `SUP`, `WAR` dung dang `PREFIX-000001`; `ORD`, `INV`, `IMP`, `WREQ`, `DUS`
  dung dang `PREFIX-ddmmyyyy-000001`. Counter duoc luu tai
  `system/id_counters.txt`, khong giam counter khi xoa ban ghi.
- Khoa ngoai phai tham chieu ID day du theo cung dinh dang. ID DiscountCode la
  `code` nghiep vu; khong dung ID so rieng de tra cuu ma giam gia.
- Repository co the log/bo qua dong parse loi. Backup `.corrupt_<timestamp>` duoc
  thuc hien rieng boi `WarrantyRequestRepository` truoc lan ghi dau tien neu no
  phat hien dong loi; khong xem day la hanh vi chung cua moi repository.
- Mat khau trong `Customers.txt` va `Employee.txt` duoc bam bang OpenSSL
  `PBKDF2-HMAC-SHA256` (600.000 vong, 16 byte salt ngau nhien, dinh dang
  `pbkdf2-sha256$600000$...` qua `PasswordHasher`); khong ghi credential that.

## 2. Danh muc file va cach code su dung

| File | Entity | Repository/reader hien tai | Ghi chu |
|---|---|---|---|
| `Device/Products.txt` | Phone | `PhoneRepository` + `Phone::fromFileLine` | Du lieu chinh cua san pham. |
| `Device/Thongsokythuat.txt` | Phone detail | `PhoneRepository::loadDetailedSpecifications` | Noi dung nhieu dong, ghep vao Phone theo ID. Khong co header cot. |
| `people/Customers.txt` | Customer + Account | `CustomerRepository` | Account duoc nhung trong customer va co `accountId` rieng. |
| `people/Employee.txt` | Employee + Account | `EmployeeRepository` | Account duoc nhung trong employee va co `accountId` rieng; role code 1..3. |
| `people/Suppliers.txt` | Supplier | `SupplierRepository` | Ten nguoi lien he la mot chuoi day du. |
| `PAY/Discount.txt` | DiscountCode | `DiscountRepository` | Can dung 9 cot; type 0/1. |
| `PAY/Order/Orders.txt` | Order + OrderDetail | `OrderRepository` | Detail duoc luu nhung trong dong order. |
| `PAY/Invoices.txt` | Invoice + OrderDetail | `InvoiceRepository` | Mot invoice mau cho moi order da hoan tat. |
| `Device/StockReceipts.txt` | ImportReceipt + OrderDetail | `StockReceiptRepository` | Detail dung `OrderDetail` de tai su dung truong du lieu. |
| `Device/ProductImage.txt` | Anh san pham (metadata) | `ProductImageRepository` | Quản lý đường dẫn ảnh chính & phụ của từng sản phẩm. |
| `Device/ProductMarketing.txt` | Marketing & Khuyến mãi | `ProductMarketingRepository` | Giá gốc niêm yết, thời hạn sale, trả góp, màu sắc, bảo hành. |
| `Device/ProductDescriptions.txt` | Mô tả chi tiết sản phẩm | `ProductDescriptionRepository` | Điểm nổi bật và đoạn văn mô tả chi tiết của từng máy. |
| `Device/ProductReviews.txt` | Đánh giá sản phẩm | `ReviewManager` | 6 cột (`phoneId\|...\|reviewTime`), ngày giờ `DD/MM/YYYY HH:MM:SS`, ghi nguyên tử + `TextCodec`. |
| `Device/SupplierProducts.txt` | Liên kết NCC - Sản phẩm | `SupplierService` | 2 cột `supplierId\|phoneId`. |
| `system/StoreSettings.txt` | Cài đặt & Chính sách chung | `StoreSettingsRepository` | `key\|value`, có khóa `schema_version\|2`. |
| `system/id_counters.txt` | Bộ đếm sinh mã tự tăng | `IdGenerator` | `<PREFIX>\|<counter>` hoặc `<PREFIX>\|<DDMMYYYY>\|<counter>`. |
| `warranty/Warranties.txt` | Hồ sơ bảo hành IMEI | `WarrantyRepository` | 9 cột theo `SchemaHelper::WARRANTIES_HEADER` (giữ sẵn cho hướng mở rộng IMEI `A6`). |
| `PAY/WarrantyRequests.txt` | WarrantyRequest | `WarrantyRequestRepository` | Nguồn dữ liệu duy nhất đang hoạt động cho yêu cầu bảo hành; 11 cột, status 0..3. |
| `realTime.txt` | Đồng hồ giả lập | `RealTimeManager` | 1 dòng đơn `DD/MM/YYYY HH:MM:SS` (tương thích ngược đọc `YYYY-MM-DD`). |

*(Ghi chú Bước 2: Tệp trùng 10 cột `warranty/WarrantyRequests.txt` không được sử dụng trong production đã bị xóa khỏi `data/` từ Bước 2; toàn bộ nghiệp vụ yêu cầu bảo hành dùng duy nhất `PAY/WarrantyRequests.txt`.)*

Gio hang la trang thai phien lam viec trong RAM (`AppController::userCarts`), khong co file persistence.
Bao cao doanh thu/ton kho duoc tinh tu entity, khong co file bao cao dau vao.
Repository khong tu dong nap khi constructor chay; entry point phai goi
`loadFromFile()` cho tung repository muon su dung.

## 3. San pham - `Device/Products.txt`

Schema:

```text
id|phoneName|brand|operatingSystem|importPrice|sellingPrice|quantity|manufacturer|specifications
```

- `id`: khoa san pham, duy nhat; vi du `PHN-000101`.
- `phoneName`: ten catalog; cac ky tu `,` hoac `;` trong ten san pham duoc
  `TextCodec::escapeSubField` ma hoa an toan khi ghi lồng trong `details` cua don/hoa don/phieu nhap.
- `brand`, `operatingSystem`, `manufacturer`: text khong rong.
- `importPrice`, `sellingPrice`: VND nguyen; gia nhap >= 0, gia ban > 0.
- `quantity`: ton kho hien tai (so dien thoai vat ly), >= 0.
- `specifications`: tom tat de hien thi; co the chua dau phay vi cot cap mot tach
  bang `|`.

Code chap nhan format cu 7 cot va format 9 cot. Chuan moi cho data demo la 9 cot.
`Phone::toFileString()` giu tom tat trong Products.txt; thong so chi tiet doc tu
file rieng. `Phone` hien chua co truong bao hanh, serial/IMEI, active/discontinued,
thue suat hoac vi tri ke; khong tu y them cot vao file nay vi serializer hien tai
se lam mat cac cot khong biet khi luu lai.

## 4. Thong so chi tiet - `Device/Thongsokythuat.txt`

Format ma `PhoneRepository::loadDetailedSpecifications()` dang doc:

```text
<productId>|
<dong mo ta 1>
<dong mo ta 2>

<productId-khac>|
<mo ta>
```

- Moi block bat dau bang ID ton tai trong `Products.txt`, tiep theo la `|`.
- Cac dong tiep theo thuoc block do cho den marker ID tiep theo.
- Khong chen header, khong dung marker ID trung, va dung ID san pham duy nhat.
- Noi dung hien duoc giu trong `Phone::detailedSpecifications`; hien khong duoc
  ghi nguoc vao Products.txt boi serializer.
- Data demo co tom tat catalog cho moi phone. Block cua phone 101 co mo ta chi
  tiet legacy; cac truong chua co nguon xac nhan khong nen duoc dien bang thong
  so phong doan.

## 5. Khach hang - `people/Customers.txt`

Schema (chuan v2 — 12 cot):

```text
id|firstName|middleName|lastName|phoneNumber|email|username|password|points|address|accountId|active
```

`id`, `username` va `phoneNumber` can duy nhat; `points` la so nguyen khong am.
So dien thoai demo theo quy tac service hien co: 10-11 chu so, bat dau bang 0.
Email va dia chi la thong tin demo. Mat khau duoc bam bang OpenSSL
`PBKDF2-HMAC-SHA256` (`pbkdf2-sha256$600000$...`). Parser van doc tuong thich
ngược cac dong/header v1 (10-11 cot hoac cot `Email` viet hoa).

Khong tach Accounts.txt: model Customer chua Account va serializer/parser doc
username/password/accountId/active trong cung dong. `accountId` dung tien to `ACC`,
`active` la `1` (hoat dong) hoac `0` (bi khoa).

## 6. Nhan vien - `people/Employee.txt`

Schema (chuan v2 — 13 cot):

```text
id|firstName|middleName|lastName|phoneNumber|email|username|password|role|address|salary|accountId|active
```

- Role code parser hien tai: `1=ADMIN`, `2=SALE_EMPLOYEE`,
  `3=WAREHOUSE_EMPLOYEE`.
- Salary la VND nguyen, khong am.
- Data mau gom mot Admin, mot Sales Employee va mot Warehouse Employee.
- Serializer va parser dung cung role code `1..3`.
- Mat khau duoc bam `PBKDF2-HMAC-SHA256` (`pbkdf2-sha256$600000$...`).
- `accountId` (`ACC-...`) va `active` (`1`/`0`) da nam trong schema chuan v2
  va duoc luu ben vung cung ban ghi employee (van doc tuong thich nguoc v1 10-11 cot).

## 7. Nha cung cap - `people/Suppliers.txt`

Schema:

```text
id|companyName|taxCode|contactPerson|phoneNumber|email|address
```

Contact person la mot chuoi day du; taxCode va contact data trong bo mau la gia
lap. Moi supplier duoc dung boi receipt phai ton tai truoc trong file nay.

## 8. Ma giam gia - `PAY/Discount.txt`

Schema:

```text
code|type|value|startDate|endDate|minOrder|maxDiscount|maxUsage|usedCount
```

- `type`: `0=PERCENTAGE`, `1=FIXED_AMOUNT`.
- Percentage `value` la phan tram 0..100; `maxDiscount` la tran giam VND.
- Fixed amount `value` la VND; `maxDiscount` trong data demo bang value.
- `minOrder`, `maxDiscount` la VND; `maxUsage > 0`, `0 <= usedCount <= maxUsage`.
- `endDate` khong nho hon `startDate`.
- Code mau co hieu luc nam 2026–2027. `Orders.txt` (cot 12) va `Invoices.txt`
  (cot 9) trong data mau dang la schema v2, co `discountCode`. Code schema dich
  v3 them `vatRate|vatAmount` vao cuoi order va invoice.
- Data checkout co 10 dong ban ghi nhung chi 5 code duy nhat; moi code xuat hien
  2 lan. Repository giu record duplicate, con HashTable index overwrite key
  trung; khong coi cac duplicate nay la seed data hop le.

## 9. Don hang - `PAY/Order/Orders.txt`

Schema trong checkout (v2):

```text
id|customerId|deliveryMethod|paymentMethod|status|orderTime|discountAmount|receiverName|phone|address|details|discountCode
```

- `deliveryMethod`: `0=PICKUP`, `1=DELIVERY`.
- `paymentMethod`: `0=CASH`, `1=BANK_TRANSFER`, `2=CREDIT_CARD`.
- `status`: `0=PENDING`, `1=CONFIRMED`, `2=PREPARING`,
  `3=READY_FOR_PICKUP`, `4=SHIPPING`, `5=COMPLETED`, `6=CANCELLED`.
- `details`: danh sach `phoneId,phoneName,quantity,unitPrice`, ngan cach bang
  `;`. Unit price la gia ban snapshot tai thoi diem dat hang.
- `discountCode`: Mã giảm giá đã áp dụng (nếu không dùng voucher thì để trống).
Schema v3 them `vatRate|vatAmount` sau `discountCode`; model/serializer doc
v1/v2 va ghi v3. Data mau hien tai van co header va records 12 cot.
- Moi customer/phone ID phai co trong file entity tuong ung.
- Chi don da `COMPLETED` moi co invoice trong bo data demo. Don PENDING khong
  lam giam so luong ton kho trong phep doi soat demo.

## 10. Hoa don - `PAY/Invoices.txt`

Schema trong checkout (v2):

```text
id|orderId|customerId|employeeId|paymentMethod|createTime|discountAmount|details|discountCode
```

- `discountCode`: Mã giảm giá liên kết từ đơn hàng hoặc mã áp dụng tại quầy POS (để trống nếu không áp dụng voucher).
Schema v3 them `vatRate|vatAmount` sau `discountCode`; records cu duoc danh dau
legacy/no VAT va khong bi tinh lai. Data mau hien tai van co header va records 9 cot.
Moi `orderId` chi co mot invoice; order, customer, employee phai ton tai. Bo
data demo tao invoice cho don da hoan tat, paymentMethod khop order, details va
discount khop order. Hien tai Invoice khong luu payment status/transaction ID,
thue, dia chi cua cua hang hay chu ky; pham vi do an khong gia lap cac thong tin
phap ly cua hoa don dien tu.

## 11. Phieu nhap kho - `Device/StockReceipts.txt`

Schema:

```text
id|supplierId|employeeId|importTime|details
```

`details` dung cung format detail 4 truong nhu order, nhung truong `unitPrice`
la gia nhap. Supplier, employee va phone phai ton tai. Bo data demo tinh ton
kho hien tai tu tong nhap tru don COMPLETED:

| Phone ID | Nhap | Da ban trong don hoan tat | Ton hien tai |
|---|---:|---:|---:|
| 101 | 45 | 3 | 42 |
| 102 | 20 | 2 | 18 |
| 103 | 25 | 0 | 25 |
| 104 | 15 | 0 | 15 |
| 105 | 35 | 5 | 30 |
| 106 | 50 | 0 | 50 |
| 107 | 15 | 3 | 12 |

Day la ledger demo don gian, khong co opening balance, adjustment, return,
damaged stock hay nhieu kho. Neu them cac nghiep vu do, can mo rong entity va
quy tac doi soat; khong tu sua quantity mau de "can" ma khong co giao dich giai
thich.

## 12. Anh san pham - `Device/ProductImage.txt`

Schema catalog de danh dau anh:

```text
productId|imagePath|isPrimary|displayOrder
```

`imagePath` la duong dan tuong doi voi thu muc `data/`, vi du
`Device/productImages/oppo_reno_16_f_5g_bac.png`; khong ghi duong dan tuyet doi
tren may ca nhan. `isPrimary` la 0/1, `displayOrder` bat dau tu 1.

`ProductImageRepository` da duoc cai dat va tich hop trong `PhoneService` /
`ProductController` (dong thoi ho tro doc tuong thich nguoc dinh dang cu `id link`).
Bo data chi tro den asset dang co; khi them anh, chi them duong dan sau khi asset
ton tai va duoc phep su dung.

## 13. Yêu cầu bảo hành sản phẩm - `PAY/WarrantyRequests.txt`

Schema đầy đủ 11 cột phân cách bằng dấu gạch đứng `|`:

```text
id|orderId|phoneId|phoneName|customerId|createdAt|status|issueDescription|technicianNote|resolution|updatedAt
```

### Chi tiết các trường:
- `id`: Khóa chính định dạng `WREQ-ddmmyyyy-000001` (xác thực qua `IdGenerator::isValidId(id, "WREQ", true)`).
- `orderId`: Khóa ngoại tham chiếu `Order` (`ORD-ddmmyyyy-000001`). Đơn hàng bắt buộc phải ở trạng thái `COMPLETED` (5).
- `phoneId`: Khóa ngoại tham chiếu `Phone` (`PHN-000101`). Bắt buộc phải là sản phẩm có mặt trong chi tiết đơn hàng `orderId`.
- `phoneName`: Tên sản phẩm tại thời điểm tạo phiếu (hỗ trợ hiển thị độc lập).
- `customerId`: Khóa ngoại tham chiếu `Customer` (`CUS-000001`). Cho phép để trống `""` đối với đơn hàng bán tại quầy (POS walk-in).
- `createdAt`: Thời điểm lập yêu cầu bảo hành, định dạng `DD/MM/YYYY HH:MM:SS`.
- `status`: Mã trạng thái bảo hành (số nguyên `0..3`):
  - `0`: `RECEIVED` (Mới tiếp nhận)
  - `1`: `PROCESSING` (Đang xử lý / Đang sửa chữa)
  - `2`: `RESOLVED` (Hoàn tất bảo hành - Trạng thái cuối)
  - `3`: `REJECTED` (Từ chối bảo hành - Trạng thái cuối)
- `issueDescription`: Mô tả sự cố từ khách hàng. Tầng nhập giữ quy tắc làm sạch (`sanitizeText`: thay `|` thành `/`, xóa `\r`, `\n`, `\t`, trim, tối đa 500 ký tự UTF-8), đồng thời lớp lưu trữ `WarrantyRequest::toFileString()` / `fromFileLine()` mã hóa/giải mã nguyên vẹn qua `TextCodec`.
- `technicianNote`: Ghi chú kỹ thuật viên trong quá trình chẩn đoán/sửa chữa. Làm sạch tương tự.
- `resolution`: Kết quả giải quyết hoặc lý do từ chối. Bắt buộc không được để trống khi chuyển sang `RESOLVED` hoặc `REJECTED`.
- `updatedAt`: Thời điểm cập nhật trạng thái gần nhất, định dạng `DD/MM/YYYY HH:MM:SS`.

### Ràng buộc nghiệp vụ và Máy trạng thái (State Machine):
1. **Ràng buộc tạo phiếu**:
   - Đơn hàng phải tồn tại và có trạng thái `COMPLETED`.
   - Sản phẩm `phoneId` phải nằm trong đơn hàng.
   - Nếu đơn hàng có gắn `customerId`, phiếu bảo hành phải gắn đúng `customerId` đó; nếu đơn là vãng lai (`customerId == ""`), phiếu bảo hành phải có `customerId == ""`.
   - Thời điểm tạo phiếu phải trong hạn bảo hành (`now <= expireDate`, với `expireDate = startDate.addMonths(12)`).
   - Số lượng yêu cầu bảo hành đang mở (`RECEIVED` hoặc `PROCESSING`) không được vượt quá số lượng sản phẩm đã mua trong đơn (`openRequests < quantity`).
   - Mô tả sự cố sau làm sạch không được để trống.
2. **Quy tắc chuyển trạng thái**:
   - `RECEIVED` (0) chỉ được chuyển sang `PROCESSING` (1) hoặc `REJECTED` (3).
   - `PROCESSING` (1) chỉ được chuyển sang `RESOLVED` (2) hoặc `REJECTED` (3).
   - `RESOLVED` (2) và `REJECTED` (3) là hai trạng thái cuối (terminal state), không thể thay đổi trạng thái nữa.
   - Khi chuyển sang `RESOLVED` hoặc `REJECTED`, bắt buộc phải có nội dung trong `technicianNote` hoặc `resolution`.
3. **An toàn dữ liệu**:
   - Repository sử dụng `FileHelper::atomicWrite` tránh mất dữ liệu khi crash/lỗi đĩa.
   - Nếu phát hiện dòng lỗi khi nạp, file gốc được tự động sao lưu thành `<file>.corrupt_<timestamp>` trước lần ghi đè đầu tiên và hoàn nguyên RAM nếu ghi đĩa thất bại.

## 14. Cac tep cau hinh, phu tro & du lieu khong tao thanh file rieng

### Cac tep cau hinh & phu tro khac
- `Device/ProductReviews.txt`: header `phoneId|customerId|customerName|ratingStars|comment|reviewTime` (`reviewTime` chuan `DD/MM/YYYY HH:MM:SS`, ghi nguyen tu + `TextCodec` qua `ReviewManager`).
- `Device/SupplierProducts.txt`: header `supplierId|phoneId` (`SupplierService`, ho tro `SchemaHelper` & BOM strip).
- `system/StoreSettings.txt`: header `key|value`, gom cac khoa chinh sach cua hang va khoa `schema_version|2` phuc vu `DataMigrator`.
- `warranty/Warranties.txt`: header 9 cot `id|phoneId|phoneName|imei|customerId|invoiceId|startDate|endDate|status` (`WarrantyRepository`).
- `realTime.txt`: 1 dong duy nhat luu moc dong ho gia lap `DD/MM/YYYY HH:MM:SS` (`RealTimeManager::atomicWrite`; van doc tuong thich nguoc `YYYY-MM-DD`).

### Du lieu khong tao thanh file rieng
- `Cart`/`CartItem`: tam thoi trong phien, chua co repository persistence.
- `Account`: nhung trong Customer/Employee (da co `accountId` va `active` trong file).
- Reports: tinh tu Order/Invoice/Phone.
- `PAY/WarrantyRequests.txt`: nguon duy nhat dang hoat dong cho yeu cau bao hanh (`WarrantyRequestRepository`). File cu 10 cot `warranty/WarrantyRequests.txt` khong co trong checkout hien tai.

`WarrantyRepository` va `Warranty` model cho `warranty/Warranties.txt` co trong
source va duoc DataMigrator doc khi chay migrate, nhung `main.cpp` khong tao
repository nay trong runtime. Khong xem file IMEI nay la nguon dang chay cua UI;
flow bao hanh runtime la `PAY/WarrantyRequests.txt`.
- Khong co file payment transaction, stock adjustment, return, login audit hay backup snapshot trong bo data hien tai. (Luu y: ma giam gia ap dung duoc luu o cot `discountCode` trong `Orders.txt`/`Invoices.txt`; ho so IMEI `warranty/Warranties.txt` giu nguyen cho huong mo rong `A6` sau nay).

Khong can tao file rong cho cac entity tren neu chua co code doc/ghi; file khong
duoc su dung de tao cam giac tinh nang da duoc implement.

## 15. Enum codes

| Enum | Code file | Gia tri |
|---|---:|---|
| Employee role | 1 | ADMIN |
| Employee role | 2 | SALE_EMPLOYEE |
| Employee role | 3 | WAREHOUSE_EMPLOYEE |
| DeliveryMethod | 0 | PICKUP |
| DeliveryMethod | 1 | DELIVERY |
| PaymentMethod | 0 | CASH |
| PaymentMethod | 1 | BANK_TRANSFER |
| PaymentMethod | 2 | CREDIT_CARD |
| OrderStatus | 0 | PENDING |
| OrderStatus | 1 | CONFIRMED |
| OrderStatus | 2 | PREPARING |
| OrderStatus | 3 | READY_FOR_PICKUP |
| OrderStatus | 4 | SHIPPING |
| OrderStatus | 5 | COMPLETED |
| OrderStatus | 6 | CANCELLED |
| DiscountType | 0 | PERCENTAGE |
| DiscountType | 1 | FIXED_AMOUNT |
| WarrantyStatus | 0 | RECEIVED |
| WarrantyStatus | 1 | PROCESSING |
| WarrantyStatus | 2 | RESOLVED |
| WarrantyStatus | 3 | REJECTED |

## 16. Checklist truoc khi commit data

1. Tat ca repository input co header dung chinh xac va dung so cot.
2. Moi primary ID duy nhat; usernames, email va phone khong bi dung lai khi
   nghiep vu yeu cau duy nhat.
3. Moi foreign key ton tai: customer/order, employee/invoice, supplier/receipt,
   phone trong order/invoice/receipt/spec/image, orderId/phoneId/customerId trong warranty (với customerId có thể để trống nếu là đơn POS vãng lai).
4. Detail quantity > 0; gia khong am; enum nam trong mien; discount khong vuot
   subtotal; total tinh dung.
5. Moi invoice khop mot order; invoice detail, customer, method, discount va
   thoi gian hop ly.
6. Ton phone bang tong receipt + opening stock + adjustment - completed sales
   - write-off + returns. Neu chua co cac loai giao dich nay thi ghi ro cong
   thuc don gian dang ap dung.
7. Moi image path tro den file that, tuong doi voi data root (da duoc `ProductImageRepository` nap va luu tru).
8. Chay bo kiem thu tren ban sao thu muc data (thong qua `PathHelper::setDataRoot`) de kiem tra header (`SchemaHelper`), round-trip `fromFileLine(toFileString(x)) == x` voi ky tu dac biet/tieng Viet va tinh idempotent cua `pbl2_gtk4.exe --migrate`. Khong chay test ghi tren bo data goc.
9. Khi nang cap schema, luon cap nhat `SchemaHelper` va `DataMigrator` kem kiem dem ban ghi TRƯỚC/SAU; khong coi data sach la bang chung parser da dung.
