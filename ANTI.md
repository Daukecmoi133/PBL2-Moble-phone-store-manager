Analyzed ANTI.md:L1-57
Analyzed CartController.cpp:L1-100
Analyzed CartController.cpp:L101-160
Analyzed OrderController.cpp:L1-100
Analyzed OrderController.cpp:L101-173
Ran check addPoints in InvoiceController.cpp
Analyzed AccountController.cpp:L1-60
Analyzed AccountController.cpp:L61-120
Ran check updateProfile in AppController.cpp
Analyzed MockDataStore.h:L1-90
Ran check logout in AppController.cpp
Ran check initCart in MockDataStore.h
Analyzed CustomerController.cpp:L1-60
Analyzed CustomerController.cpp:L61-165
Analyzed EmployeeController.cpp:L1-60
Analyzed DiscountController.cpp:L1-50
Analyzed TransactionCoordinator.h:L100-140
Ran check password handling
Analyzed AppController.cpp:L220-280
Analyzed ProductController.cpp:L1-70
Analyzed InventoryController.cpp:L1-60
Analyzed InventoryController.cpp:L130-220
Analyzed InventoryController.cpp:L60-120
Analyzed InventoryController.cpp:L125-140
Analyzed InvoiceController.cpp:L1-60
Analyzed InvoiceController.cpp:L150-170
Analyzed InvoiceController.cpp:L90-149
Analyzed AppControllerSupport.h:L1-70
Ran find REQUIRE_ macros
Analyzed ReportController.cpp:L1-60
Ran find Vector class definition
Analyzed Vector.h:L1-90
Analyzed EmployeeService.h:L1-100
Ran find Employee model files
Analyzed Employee.h:L1-60
Ran list files in source/controllers
Analyzed CartController.cpp:L160-260
Analyzed Products.txt:L1-8
Ran check phoneService in OrderController.cpp
Ran check createInvoiceFromOrder implementation
Analyzed InvoiceController.cpp:L195-220
Analyzed InvoiceController.cpp:L170-195
Analyzed AccountController.cpp:L110-180
Analyzed AccountController.cpp:L200-260
Analyzed main.cpp:L1-100
Analyzed main.cpp:L100-122
Analyzed AppController.cpp:L1-120

Sau khi đọc kỹ tệp [`ANTI.md`](ANTI.md) và trực tiếp đối chiếu, rà soát toàn bộ mã nguồn của tầng Model, Service, Controller và Mock Data Store, tôi xin báo cáo kết quả đánh giá chi tiết theo 2 nội dung mà bạn yêu cầu:

---

# PHẦN 1: KIỂM TRA CÁC VẤN ĐỀ ĐƯỢC NÊU TRONG `ANTI.md`

Tất cả các nhận định và phân tích trong tệp [`ANTI.md`](ANTI.md) là **hoàn toàn chính xác 100%** so với thực tế triển khai trong mã nguồn. Dưới đây là bằng chứng cụ thể:

### 1. Giỏ hàng dùng chung một biến toàn cục (Mức độ: Rất nghiêm trọng)
* **Vị trí code**:
  - [`UI/mock/MockDataStore.h:54`](UI/mock/MockDataStore.h#L54): Khai báo duy nhất `CartSummaryViewModel customerCart;`.
  - [`source/controllers/CartController.cpp:8-15`](source/controllers/CartController.cpp#L8-L15):
    ```cpp
    CartSummaryViewModel AppController::getCart(const std::string& customerId) {
        auto& store = MockDataStore::getInstance();
        if (store.customerCart.customerId != customerId) {
            store.customerCart.customerId = customerId;
        }
        store.customerCart.recalculate();
        return store.customerCart;
    }
    ```
  - [`source/controllers/CartController.cpp:87-89`](source/controllers/CartController.cpp#L87-L89) & [`101-103`](source/controllers/CartController.cpp#L101-L103): Các hàm `removeFromCart` và `applyCoupon` đặt `(void)customerId;` và bỏ qua hoàn toàn ID khách hàng, thao tác trực tiếp lên biến giỏ hàng đơn nhất.
  - [`UI/mock/MockDataStore.h:824-850`](UI/mock/MockDataStore.h#L824-L850): Hàm `initCart()` khởi tạo sẵn 2 sản phẩm mẫu và voucher `SALE10` mặc định cho `CUS-000001`.
* **Hậu quả thực tế**:
  Khi khách A đăng xuất, khách B đăng nhập vào cùng ứng dụng thì giỏ hàng của khách B **chứa nguyên vẹn các sản phẩm và mã voucher mà khách A đã chọn**. Khi khách B thanh toán, đơn hàng sẽ đặt các sản phẩm của khách A dưới tên của khách B.

---

### 2. Tầng Controller chưa ràng buộc định danh phiên của khách hàng (Mức độ: Nghiêm trọng)
* **Vị trí code**:
  - [`source/controllers/OrderController.cpp:43-51`](source/controllers/OrderController.cpp#L43-L51):
    ```cpp
    std::vector<OrderItemViewModel> AppController::getCustomerOrders(const std::string& customerId) {
        ...
        for (const auto& ord : store.orders) {
            if (ord.customerId == customerId || customerId.empty()) {
                result.push_back(ord);
            }
        }
    }
    ```
    Nếu `customerId` để trống, controller trả về **tất cả đơn hàng của toàn bộ khách hàng** trong hệ thống. Nếu truyền `customerId` của người khác, controller trả về đơn của người đó mà không kiểm tra xem caller có phải là chính khách hàng đó hay không.
  - [`source/controllers/OrderController.cpp:54-60`](source/controllers/OrderController.cpp#L54-L60) (`getOrderById`) và [`153-172`](source/controllers/OrderController.cpp#L153-L172) (`cancelOrder`): Không kiểm tra quyền sở hữu đơn hàng. Khách A có thể hủy hoặc xem chi tiết đơn hàng của khách B nếu có `orderId`.
  - [`source/controllers/CartController.cpp:138-143`](source/controllers/CartController.cpp#L138-L143) (`checkout`):
    ```cpp
    const std::string customerId =
        request.customerId.empty() ? currentSession.userId : request.customerId;
    ```
    Nếu `request.customerId` được truyền ID của khách khác, đơn hàng sẽ được tạo và gán cho khách hàng đó thay vì người đang đăng nhập.

---

### 3. Điểm tích lũy khi hoàn thành đơn online không được lưu bền vững (Mức độ: Nghiêm trọng)
* **Vị trí code**:
  - [`source/controllers/OrderController.cpp:122-130`](source/controllers/OrderController.cpp#L122-L130):
    ```cpp
    int pointsToAdd = static_cast<int>(ord.total / 100000.0);
    for (auto& c : store.customers) {
        if (c.id == ord.customerId) {
            c.points += pointsToAdd;
            c.updateTier();
            break;
        }
    }
    ```
    Tại đây **không hề gọi `customerService->addPoints()`**. Điểm chỉ được cộng vào vector RAM `store.customers` mà không lưu vào tệp [`data/people/Customers.txt`](data/people/Customers.txt).
  - Đối chiếu với luồng POS bán tại quầy ([`InvoiceController.cpp:246`](source/controllers/InvoiceController.cpp#L246)): Bán tại quầy có gọi `customerService->addPoints()`, được lưu trữ vĩnh viễn qua `FileTransaction`.
* **Hậu quả thực tế**:
  Khách hàng mua online, sau khi đơn chuyển sang `COMPLETED`, trên UI hiển thị điểm tăng và thăng hạng. Nhưng **chỉ cần tắt ứng dụng mở lại, toàn bộ điểm tích lũy của đơn online sẽ bị mất sạch**.

---

### 4. Thao tác đổi vai trò tài khoản (`changeAccountRole`) chỉ sửa cache RAM
* **Vị trí code**:
  - [`source/controllers/AccountController.cpp:88-106`](source/controllers/AccountController.cpp#L88-L106):
    Hàm chỉ duyệt qua `store.accounts` và gán `a.role = newRole`. Không hề gọi `employeeService`, không sửa đối tượng đa hình `Employee` (`AdminEmployee`, `SalesEmployee`, `WarehouseEmployee`), và không ghi xuống tệp `Employees.txt`.
  - Đặc biệt: Mỗi khi hàm [`getAccounts()`](source/controllers/AccountController.cpp#L6-L26) được gọi (ví dụ khi admin chuyển tab hoặc refresh), `store.accounts.clear()` được gọi và nạp lại từ `employeeService`, **làm mất ngay lập tức vai trò vừa sửa**.

---

### 5. Cập nhật hồ sơ cá nhân sửa bộ nhớ RAM trước khi ghi file
* **Vị trí code**:
  - [`source/controllers/AppController.cpp:652-655`](source/controllers/AppController.cpp#L652-L655):
    Các trường `currentSession.fullName`, `phone`, `email`, `address` bị ghi đè trước khi gọi `customerService->updateCustomer` hoặc `employeeService->updateEmployee`. Nếu tầng Service ghi file thất bại và trả về lỗi, session của người dùng trên RAM vẫn hiển thị thông tin mới.

---

# PHẦN 2: CÁC LỖI NGHIÊM TRỌNG KHÁC NGOÀI `ANTI.md`

Rà soát mở rộng toàn bộ các Controller và Service đã phát hiện **thêm 4 lỗi nghiêm trọng mới** chưa được đề cập trong `ANTI.md`:

---

### 🚨 LỖI MỚI 1 (ĐẶC BIỆT NGHIÊM TRỌNG): Trừ kho của đơn hàng Online KHÔNG được lưu xuống file!
* **Bản chất**:
  1. Khi khách hàng bấm đặt hàng online (`checkout` trong [`CartController.cpp:246-254`](source/controllers/CartController.cpp#L246-L254)): Hệ thống chỉ tăng `p.reservedStock` (giữ chỗ) trong RAM mà không trừ tồn kho vật lý (vì đơn mới ở trạng thái `PENDING`).
  2. Khi nhân viên / admin bấm hoàn tất đơn online (`updateOrderStatus` thành `COMPLETED` trong [`OrderController.cpp:106-118`](source/controllers/OrderController.cpp#L106-L118)):
     ```cpp
     for (auto& p : store.products) {
         if (p.id == d.phoneId) {
             p.actualStock -= d.quantity;
             p.reservedStock -= d.quantity;
             ...
         }
     }
     ```
     Đoạn code này **chỉ trừ trên RAM của `MockDataStore`**. Trong toàn bộ file `OrderController.cpp` **không hề có một dòng nào gọi `phoneService->updateStock()`** để ghi nhận giảm kho xuống tệp [`data/Device/Products.txt`](data/Device/Products.txt)!
* **Hậu quả**:
  Điện thoại đã được đóng gói và giao thành công cho khách hàng online, nhưng **tồn kho thực tế trong file `Products.txt` không hề suy giảm**. Khi khởi động lại ứng dụng, số lượng tồn kho vẫn còn nguyên vẹn như chưa từng bán, dẫn đến thất thoát và sai lệch dữ liệu kho hàng vật lý nghiêm trọng.

---

### 🚨 LỖI MỚI 2: Rò rỉ dữ liệu nhạy cảm ở các API tra cứu Controller (Data Leakage)
* **Vị trí code**:
  - [`source/controllers/CustomerController.cpp:6-19`](source/controllers/CustomerController.cpp#L6-L19) (`getCustomers`): Hoàn toàn không có kiểm tra quyền admin/sales (`REQUIRE_ADMIN_OR_SALES_ROLE()`). Bất kỳ tài khoản khách hàng nào gọi hàm này cũng có thể lấy được toàn bộ danh sách khách hàng gồm: **Họ tên, SĐT, Email, Địa chỉ nhà riêng, Điểm tích lũy và Tổng chi tiêu**.
  - [`source/controllers/EmployeeController.cpp:6-19`](source/controllers/EmployeeController.cpp#L6-L19) (`getEmployees`): Không có kiểm tra quyền admin. Bất kỳ tài khoản nào cũng có thể đọc danh sách toàn bộ nhân sự cùng **mức lương cơ bản (`salary`)**, số điện thoại và địa chỉ cá nhân.
  - [`source/controllers/InvoiceController.cpp:6-8`](source/controllers/InvoiceController.cpp#L6-L8) (`getAllInvoices`): Không có kiểm tra vai trò, bất kỳ ai cũng có thể đọc toàn bộ lịch sử hóa đơn bán lẻ của cửa hàng.
  - [`source/controllers/ReportController.cpp:21`](source/controllers/ReportController.cpp#L21) (`getDashboardStats`): Không kiểm tra quyền admin, để lộ tổng doanh thu, lợi nhuận, giá vốn và chi tiết dòng tiền của doanh nghiệp.

---

### 🚨 LỖI MỚI 3: Thao tác Bán hàng tại quầy (POS) và Xóa khách hàng thiếu kiểm tra phân quyền
* **Vị trí code**:
  - [`source/controllers/InvoiceController.cpp:89-100`](source/controllers/InvoiceController.cpp#L89-L100) (`createPosInvoice`): Không có `REQUIRE_ADMIN_OR_SALES_ROLE()`. Bất kỳ ai cũng có thể tự gọi hàm xuất hóa đơn bán lẻ POS và tự động trừ kho hàng.
  - [`source/controllers/CustomerController.cpp:128-132`](source/controllers/CustomerController.cpp#L128-L132) (`deleteCustomer`): Không có `REQUIRE_ADMIN_ROLE()`. Bất kỳ người dùng nào cũng có thể gọi xóa khách hàng khỏi tệp dữ liệu gốc.

---

### 🚨 LỖI MỚI 4: Hàm đăng xuất (`logout`) không dọn dẹp phiên và dữ liệu RAM
* **Vị trí code**:
  - [`source/controllers/AppController.cpp:595`](source/controllers/AppController.cpp#L595):
    ```cpp
    void AppController::logout() { currentSession = UserSessionViewModel(); }
    ```
    Hàm chỉ xóa `currentSession`, để lại toàn bộ giỏ hàng, mã giảm giá đang áp dụng và các bộ đệm giao diện của người dùng trước đó.

---

# TỔNG HỢP BẢNG ĐÁNH GIÁ RỦI RO & ĐỀ XUẤT KHẮC PHỤC

| STT | Vấn đề phát hiện | Nguồn gốc | Mức độ | Đề xuất giải pháp khắc phục |
|:---:|---|---|:---:|---|
| **1** | Giỏ hàng dùng chung một biến `customerCart` | `ANTI.md` | **Rất cao** | Chuyển sang cấu trúc `std::map<std::string, CartSummaryViewModel> userCarts` theo `customerId` hoặc reset giỏ hàng khi đăng xuất. |
| **2** | **Trừ kho đơn online không lưu xuống file khi hoàn thành** | **Phát hiện mới** | **Rất cao** | Trong `OrderController::updateOrderStatus`, khi đơn chuyển sang `COMPLETED`, phải gọi `phoneService->updateStock(d.phoneId, -d.quantity)` qua `FileTransaction`. |
| **3** | **Điểm đơn online không lưu xuống `Customers.txt`** | `ANTI.md` | **Cao** | Gọi `customerService->addPoints(ord.customerId, pointsToAdd)` khi đơn online hoàn tất. |
| **4** | Đơn hàng, hủy đơn, checkout không ràng buộc quyền sở hữu | `ANTI.md` | **Cao** | Nếu `currentSession.isCustomer()`, bắt buộc dùng `currentSession.userId` cho `customerId`, kiểm tra `ord.customerId == currentSession.userId` trước khi cho xem/hủy đơn. |
| **5** | Rò rỉ thông tin khách hàng, nhân viên, lương, hóa đơn, doanh thu | **Phát hiện mới** | **Cao** | Thêm macro `REQUIRE_ADMIN_ROLE` và `REQUIRE_ADMIN_OR_SALES_ROLE` cho `getCustomers`, `getEmployees`, `getAllInvoices`, `getDashboardStats`. |
| **6** | `createPosInvoice` & `deleteCustomer` thiếu kiểm tra vai trò | **Phát hiện mới** | **Trung bình** | Thêm phân quyền tầng Controller ngăn chặn thao tác trái phép. |
| **7** | Đổi vai trò tài khoản chỉ sửa RAM, mất ngay khi reload | `ANTI.md` | **Trung bình** | Cập nhật đối tượng `Employee` đa hình tương ứng trong `employeeService` và lưu xuống `Employees.txt`. |
| **8** | `updateProfile` gán session RAM trước khi lưu file | `ANTI.md` | **Thấp** | Chỉ cập nhật `currentSession` sau khi Service lưu file thành công. |

Bạn có muốn tôi tiến hành khắc phục các lỗi nghiêm trọng trên (đặc biệt là lỗi **cô lập giỏ hàng**, **lưu trừ kho & tích điểm cho đơn online**, và **ràng buộc quyền sở hữu ở Controller**) ngay bây giờ không?