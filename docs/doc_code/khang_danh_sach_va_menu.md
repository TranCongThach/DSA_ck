# Hướng dẫn đọc code: Danh sách gần đây và menu (Khang)

## 1. Phần này làm gì
File [src/core/recent_list.h](../../src/core/recent_list.h) cài đặt `RecentList` bằng danh sách liên kết đôi kèm mảng con trỏ `nodes_` để lưu K sản phẩm biến động gần nhất (phục vụ R3).
File [src/ui/menu.cpp](../../src/ui/menu.cpp) và [src/main.cpp](../../src/main.cpp) đọc lệnh người dùng, gọi `Engine` và `csv_storage`.
Theo chú thích trong code, `touch` đạt O(1) trung bình dồn nhờ `nodes_[slot]` trỏ thẳng tới nút.

## 2. Thứ tự nên đọc
1. `unlink(node)` và `linkFront(node)` trong `recent_list.h`: giữ liên kết hai chiều `head_`, `tail_`, `prev`, `next` luôn khớp khi tháo hoặc gắn nút ở đầu.
2. `dropOldest()`: giữ kích thước không vượt `limit_` bằng cách tháo `tail_`, đặt `nodes_[oldest->slot] = nullptr` và giải phóng bộ nhớ.
3. `touch(slot)`: đưa sản phẩm lên đầu (`linkFront`), tạo nút mới nếu `nodes_[slot]` là `nullptr`, rồi gọi `dropOldest()` nếu `size_ > limit_`.
4. `setLimit(k)`: giữ điều kiện `k >= 1`; nếu giảm `K` thì bỏ bớt từ `tail_` cho tới khi `size_ <= limit_`.
5. `items()` và `isValid()`: duyệt từ `head_` tới `tail_` để trả danh sách mới nhất trước và kiểm tra bất biến hai chiều.
6. `runMenu` và `handlePlaceOrder` trong `menu.cpp`: đọc từng dòng bằng `readLine`, trả `false` khi hết input để thoát mà không tạo đơn dở.

## 3. Ví dụ trace tay
Lấy `testD2Example` trong [tests/test_recent_list.cpp](../../tests/test_recent_list.cpp) với `RecentList r(3)`:
1. Khởi tạo: `head_ = nullptr`, `tail_ = nullptr`, `size_ = 0`, `limit_ = 3`.
2. `r.touch(1)`: tạo nút `1`, `nodes_[1]` trỏ tới nút `1`, `size_ = 1`. Danh sách: `[1]`, `head_ = 1`, `tail_ = 1`.
3. `r.touch(2)`: tạo nút `2`, gắn đầu, `size_ = 2`. Danh sách: `[2, 1]`, `head_ = 2`, `tail_ = 1`.
4. `r.touch(3)`: tạo nút `3`, gắn đầu, `size_ = 3`. Danh sách: `[3, 2, 1]`, `head_ = 3`, `tail_ = 1`.
5. `r.touch(1)` (E10): `nodes_[1]` đã tồn tại, `unlink(1)` gỡ `1` khỏi cuối (`tail_` thành `2`), `linkFront(1)` gắn lên đầu, `size_ = 3`. Danh sách: `[1, 3, 2]`, `head_ = 1`, `tail_ = 2`.
6. `r.touch(4)` (E11): tạo nút `4`, gắn đầu thành `[4, 1, 3, 2]`, `size_ = 4 > 3`. Gọi `dropOldest()` xóa nút `2`, đặt `nodes_[2] = nullptr`, `tail_` thành `3`, `size_ = 3`. Danh sách: `[4, 1, 3]`.

## 4. Bài tập tự sửa code
1. Trong `dropOldest()`, bỏ dòng `nodes_[oldest->slot] = nullptr;`. Chạy `test_recent_list`: chương trình dừng đột ngột (không in dòng FAIL) vì `touch` dùng lại nút đã bị xóa.
2. Trong `setLimit(k)`, bỏ `if (k < 1) return false;`. Chạy `test_recent_list`: chương trình dừng đột ngột (không in dòng FAIL) ở `r.setLimit(-2)`. Tự tìm xem `dropOldest` hỏng ở đâu khi danh sách đã rỗng.
3. Trong `handlePlaceOrder` của `menu.cpp`, đổi `if (!readLine(in, row)) return false;` thành `if (!readLine(in, row)) break;`. Chạy `test_menu`: mục 4 (hết input giữa chừng) sẽ báo lỗi vì vẫn đặt đơn dở.

## 5. Câu hỏi tự kiểm tra
1. Tại sao `RecentList` cần thêm mảng `nodes_` bên cạnh con trỏ `head_` và `tail_`?
2. R3 khác LRU cache ở điểm nào trong nghiệp vụ kho hàng?
3. Khi đang có 3 phần tử và tăng `K` từ 3 lên 5, các sản phẩm đã bị loại trước đó có quay lại danh sách không?
4. Khi xuất kho một đơn có 2 dòng `SP1` rồi `SP2`, sản phẩm nào đứng ở `head_` của `RecentList`?
5. Với `K = 10` cố định, mảng dời phần tử có ưu nhược điểm gì so với danh sách liên kết đôi?
