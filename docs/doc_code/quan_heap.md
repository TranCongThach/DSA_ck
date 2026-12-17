# Hướng dẫn đọc code: Heap lưu vị trí (Quân)

## 1. Phần này làm gì
File [src/core/indexed_heap.h](../../src/core/indexed_heap.h) cài đặt `IndexedHeap` và hàm so sánh `before` để chọn đơn ưu tiên nhất và xóa đơn bất kỳ theo `slot` (phục vụ MC2, R1, R2).
Các hàm chính gồm `before`, `push`, `top`, `remove`, `update` và `build`.
Theo chú thích trong code, `top` là O(1); `remove`, `update` là O(log n) xấu nhất; `push` là O(log n) trung bình dồn; `build` là O(n).

## 2. Thứ tự nên đọc
1. `before(a, b)`: quy định thứ tự ưu tiên theo `urgency` lớn hơn, rồi `deadline`, `placedAt`, `orderId` nhỏ hơn.
2. `swapItems(i, j)`: giữ bất biến `position_[items_[k].slot] == k` mỗi khi hai phần tử đổi chỗ trong `items_`.
3. `siftUp(i)` và `siftDown(i)`: giữ tính chất heap tại một vị trí bằng cách đẩy lên cha hoặc đẩy xuống con ưu tiên hơn.
4. `restore(i)`: gọi `siftUp(i)` rồi `siftDown(i)` khi phần tử tại `i` vừa bị thay khóa hoặc thay giá trị.
5. `push(slot, key)` và `top()`: `push` từ chối `slot` âm hoặc đã có trong heap; `top` trả `-1` nếu rỗng.
6. `remove(slot)` và `build(items)`: `remove` đổi phần tử cần xóa với phần tử cuối rồi gọi `restore(i)`; `build` kiểm tra `slot` hợp lệ trước khi thay dữ liệu và vun đống từ `size() / 2 - 1`.

## 3. Ví dụ trace tay
Lấy `testRemoveMovesUp` trong [tests/test_indexed_heap.cpp](../../tests/test_indexed_heap.cpp): nạp lần lượt `slot` `0..6` với `deadline` `{1, 10, 2, 11, 12, 3, 4}` (các trường khác giống nhau).
Sau khi `push` đủ 7 phần tử:
`items_` (dạng `(slot, deadline)`): `[(0,1), (1,10), (2,2), (3,11), (4,12), (5,3), (6,4)]`, `position_ = [0, 1, 2, 3, 4, 5, 6]`.
Gọi `h.remove(3)`:
1. `i = position_[3] = 3`, `last = 6`.
2. `swapItems(3, 6)`: `items_[3] = (6,4)`, `items_[6] = (3,11)`, `position_[6] = 3`, `position_[3] = 6`.
3. `items_.pop_back()`, `position_[3] = -1`. Còn 6 phần tử: `[(0,1), (1,10), (2,2), (6,4), (4,12), (5,3)]`.
4. `i < last` (`3 < 6`) nên gọi `restore(3)`:
   - `siftUp(3)`: cha ở `1` là `(1,10)`. Vì `4 < 10`, đổi chỗ `3` và `1`: `items_[1] = (6,4)`, `items_[3] = (1,10)`, `position_[6] = 1`, `position_[1] = 3`, `i = 1`.
   - `siftUp` tiếp: cha ở `0` là `(0,1)`. `before((6,4), (0,1))` là `false`, dừng.
   - `siftDown(3)`: con trái `2*3 + 1 = 7 >= 6`, dừng.
Kết quả: `items_ = [(0,1), (6,4), (2,2), (1,10), (4,12), (5,3)]`, `position_ = [0, 3, 2, -1, 4, 5, 1]`, `top()` vẫn là `0`.

## 4. Bài tập tự sửa code
1. Trong `restore(i)`, bỏ dòng `siftUp(i);`. Chạy `test_indexed_heap`: `testRemoveMovesUp` và `testUpdate` sẽ báo lỗi ở `h.isValid()`.
2. Trong `swapItems(i, j)`, bỏ hai dòng cập nhật `position_`. Chạy `test_indexed_heap`: `testRemoveMovesUp`, `testRemoveMovesDown`, `testUpdate` và `testBuild` sẽ báo lỗi ở `h.isValid()`.
3. Trong `before(a, b)`, đổi `a.urgency > b.urgency` thành `a.urgency < b.urgency`. Chạy `test_indexed_heap`: `testComparator`, `testD2Example` và `testUpdate` sẽ báo lỗi.

## 5. Câu hỏi tự kiểm tra
1. Nhờ mảng nào mà `remove(slot)` không phải quét toàn bộ `items_` để tìm đơn?
2. Vì sao khi xóa phần tử ở giữa heap, phần tử cuối đưa lên thay thế có thể phải đi lên?
3. Vì sao trong `restore(i)`, nếu `siftUp(i)` đã dời phần tử đi thì `siftDown(i)` chắc chắn dừng ngay?
4. Vì sao `build` chỉ lặp từ `size() / 2 - 1` xuống `0` thay vì từ `size() - 1`?
5. Nếu `build(items)` gặp hai phần tử trùng `slot`, dữ liệu cũ trong heap có bị mất không?
