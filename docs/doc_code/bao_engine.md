# Hướng dẫn đọc code: Engine điều phối (Bảo)

## 1. Phần này làm gì
File [src/core/types.h](../../src/core/types.h), [src/core/engine.h](../../src/core/engine.h) và [src/core/engine.cpp](../../src/core/engine.cpp) nối `HashTable`, `IndexedHeap` và `RecentList` để thực hiện toàn bộ nghiệp vụ kho và đơn hàng.
Các hàm chính gồm `addProduct`, `restock`, `placeOrder`, `retryOrder`, `shipOrder`, `cancelOrder`, `nextOrder`, `exportState` và `importState`.
Mọi hàm đều kiểm tra hết điều kiện rồi mới sửa dữ liệu, nên nếu trả về khác `Status::Ok` thì không có gì thay đổi.

## 2. Thứ tự nên đọc
1. `types.h`: giữ định nghĩa chung về `Product` (`available() = onHand - reserved`), `OrderState` và `SystemState`.
2. `addProduct` và `restock`: giữ điều kiện mã/tên sạch cho CSV, số lượng dương, không vượt `MAX_STOCK` và cập nhật `recent_` khi nhập kho.
3. `mergeLines`, `hasStockFor`, `reserveStock`: gộp các dòng trùng mã sản phẩm trước khi kiểm tra đủ hàng khả dụng để giữ hàng đồng bộ.
4. `placeOrder` và `retryOrder`: giữ bất biến `pending_` chứa đúng các đơn `Pending` và đã cộng `reserved` tương ứng.
5. `shipOrder`, `cancelOrder`, `nextOrder`: `shipOrder` trừ cả `onHand` và `reserved` rồi chạm `recent_`; `cancelOrder` chỉ trả `reserved` nếu đơn từng ở `Pending`.
6. `exportState` và `importState`: `importState` dựng trên biến `Engine fresh`, kiểm tra `held[i] == reserved`, dựng lại `pending_` và `recent_` xong mới `swap(fresh)`.

## 3. Ví dụ trace tay
Lấy `testReserveAndShip` trong [tests/test_engine.cpp](../../tests/test_engine.cpp) (ví dụ 100 trừ 20 ở D2):
1. `addProduct("SP001", "San pham SP001")` và `restock("SP001", 100, NOW)`:
   `products_[0]` có `onHand = 100`, `reserved = 0`, `available() = 100`, `lastChange = NOW`. `productIndex_` lưu `"SP001" -> 0`. `recent_` có `[0]`.
2. `placeOrder("DH001", {("SP001", 20)}, NOW, DUE, 1)`:
   - `mergeLines` giữ 1 dòng `("SP001", 20)`. `hasStockFor` thấy `100 >= 20`, gán `state = Pending`.
   - `orders_[0]` được thêm, `orderIndex_` lưu `"DH001" -> 0`.
   - `reserveStock` tăng `products_[0].reserved` lên `20` (`available() = 80`).
   - `pending_.push(0, keyOf(order))` đưa `slot 0` vào heap.
3. `shipOrder("DH001", NOW)`:
   - `products_[0]`: `onHand` thành `80`, `reserved` thành `0`, `available()` vẫn là `80`, `lastChange = NOW`, gọi `recent_.touch(0)`.
   - `orders_[0].state` thành `Completed`, `pending_.remove(0)` làm heap rỗng (`nextOrder()` trả `nullptr`).

## 4. Bài tập tự sửa code
1. Trong `placeOrder`, chuyển `orders_.push_back(order);` lên trước khi kiểm tra `mergeLines`. Chạy `test_engine`: kiểm tra E21 (mã sản phẩm không tồn tại) sẽ báo lỗi vì đơn rác vẫn thêm vào `orders_`.
2. Trong `cancelOrder`, bỏ vòng lặp trừ `reserved` khi `order.state == OrderState::Pending`. Chạy `test_engine`: các test hủy đơn sẽ báo lỗi vì `reserved` không giảm về 0.
3. Trong `importState`, bỏ kiểm tra `if (held[i] != fresh.products_[i].reserved)`. Chạy `test_engine`: test nạp `SystemState` lệch `reserved` sẽ không báo lỗi như kỳ vọng.

## 5. Câu hỏi tự kiểm tra
1. Vì sao phải gộp các dòng trùng mã sản phẩm trong `mergeLines` trước khi kiểm tra tồn kho?
2. Nếu một đơn thiếu hàng và vào `WaitingStock`, `reserved` của các sản phẩm trong đơn có thay đổi không?
3. Khi xuất kho đơn `Pending`, vì sao `available()` của sản phẩm không đổi ngay sau khi gọi `shipOrder`?
4. Trong `importState`, vì sao phải dựng toàn bộ dữ liệu vào `Engine fresh` rồi mới `swap`?
5. Vì sao trong `importState`, vòng lặp nạp `recentProductIds` chạy ngược từ cuối mảng về `0`?
