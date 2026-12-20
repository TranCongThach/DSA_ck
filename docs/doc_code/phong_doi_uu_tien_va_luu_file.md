# Hướng dẫn đọc code: Đổi ưu tiên và lưu file CSV (Phong)

## 1. Phần này làm gì
Phần này gồm `IndexedHeap::update` trong [src/core/indexed_heap.h](../../src/core/indexed_heap.h), `Engine::changeUrgency` trong [src/core/engine.cpp](../../src/core/engine.cpp) (phục vụ R1) và tầng lưu trữ [src/storage/csv_storage.h](../../src/storage/csv_storage.h), [src/storage/csv_storage.cpp](../../src/storage/csv_storage.cpp).
Các hàm chính gồm `update`, `changeUrgency`, `loadState` và `saveState`.
Theo chú thích trong code, `update` có độ phức tạp O(log n) xấu nhất.

## 2. Thứ tự nên đọc
1. `IndexedHeap::update(slot, newKey)`: kiểm tra `contains(slot)`, ghi `newKey` vào `items_[i]` rồi gọi `restore(i)` để giữ tính chất heap.
2. `Engine::changeUrgency(id, urgency)`: giữ điều kiện chỉ đổi được mức hợp lệ (`1..3`) và chỉ áp dụng cho đơn đang ở `Pending`.
3. `parseStrictLongLong` và `CsvLineReader::nextLine` trong `csv_storage.cpp`: giữ điều kiện đọc số không khoảng trắng thừa, không tràn `long long`, xử lý `CRLF` và BOM UTF-8.
4. `loadState(dir, state, error)`: chỉ ghi vào `state` khi cả 4 file đều có mặt và đọc hợp lệ hết, trả `NoData` nếu không có file nào.
5. `saveState(dir, state, error)`: ghi ra 4 file `.tmp` trước, dời file cũ sang `.bak` rồi mới đổi tên `.tmp` thành file chính để không trộn dữ liệu cũ và mới nếu lỗi.

## 3. Ví dụ trace tay
Lấy `testUpdate` trong [tests/test_indexed_heap.cpp](../../tests/test_indexed_heap.cpp): nạp `slot` `0..6` với `key(2, 100 + i, 0, "X")`.
Ban đầu: `items_ = [(0,2,100), (1,2,101), (2,2,102), (3,2,103), (4,2,104), (5,2,105), (6,2,106)]`, `position_ = [0,1,2,3,4,5,6]`.
1. `h.update(6, key(3, 106, 0, "X"))`:
   - `i = position_[6] = 6`. Ghi `items_[6].key` thành `(3, 106, 0, "X")`.
   - `siftUp(6)`: cha `2` là `(2,2,102)`, `urgency 3 > 2` nên đổi chỗ `6` và `2`. Tại `i = 2`, cha `0` là `(0,2,100)`, `3 > 2` nên đổi chỗ `2` và `0`. Dừng ở `0`.
   - `items_[0] = (6,3,106)`, `items_[2] = (0,2,100)`, `items_[6] = (2,2,102)`. `position_[6] = 0`, `top()` là `6`.
2. `h.update(6, key(1, 106, 0, "X"))`:
   - `i = position_[6] = 0`. Ghi `items_[0].key` thành `(1, 106, 0, "X")`.
   - `siftUp(0)` dừng. `siftDown(0)`: hai con `1` (`(1,2,101)`) và `2` (`(0,2,100)`), chọn `best = 2`, đổi chỗ `0` và `2`. Tại `i = 2`, hai con `5` (`(5,2,105)`) và `6` (`(2,2,102)`), chọn `best = 6`, đổi chỗ `2` và `6`.
   - Trạng thái cuối: `items_` quay lại `0..6` theo thứ tự, `position_[6] = 6`, `top()` là `0`.

## 4. Bài tập tự sửa code
1. Trong `Engine::changeUrgency`, bỏ kiểm tra `if (order.state != OrderState::Pending) return Status::NotAllowed;`. Chạy `test_engine`: kiểm tra E18 (đổi mức đơn `WaitingStock`) sẽ báo lỗi.
2. Trong `loadState`, đọc thẳng vào `state` thay vì biến `tmp`. Chạy `test_storage`: mục 9 (`state không đổi sau khi Failed`) sẽ báo lỗi.
3. Trong `saveState`, bỏ bước tạo `.bak` và ghi đè trực tiếp lên `finalPaths[i]`. Chạy `test_storage`: mục 11 (giả lập file bị khóa) sẽ báo lỗi.
4. Trong `IndexedHeap::update`, xóa dòng `siftDown(i);` trong `restore(i)`. Chạy `test_indexed_heap`: `testUpdate` và `testUpdateEdgeCases` sẽ báo lỗi khi hạ mức khẩn cấp của một đơn.
5. Trong `saveState`, bỏ kiểm tra `validateCsvFields(state, error)`. Chạy `test_storage`: mục 17 (từ chối chuỗi chứa dấu phẩy hoặc xuống dòng) sẽ báo lỗi vì dữ liệu hỏng bị ghi ra đĩa.

## 5. Câu hỏi tự kiểm tra
1. Khi hạ `urgency` của một đơn, `restore(i)` sẽ đưa phần tử đi hướng nào trong heap?
2. Vì sao `Engine::changeUrgency` phải từ chối đơn `WaitingStock` dù đơn đó chưa giao?
3. Vì sao `csv_storage` không tự tính `nextOrder` hay dựng lại `IndexedHeap`?
4. Trong `saveState`, điều gì xảy ra nếu 3 file đầu đã thay xong nhưng file thứ 4 đang bị chương trình khác khóa?
5. Tại sao `loadState` phân biệt `NoData` và `Failed` khi thiếu file?
