# Hướng dẫn đọc code: Bảng băm (Thạch)

## 1. Phần này làm gì
File [src/core/hash_table.h](../../src/core/hash_table.h) cài đặt `HashTable` bằng phương pháp nối chuỗi để ánh xạ mã chuỗi sang chỉ số `slot` (phục vụ MC1).
Các hàm chính gồm `fnv1a`, `insert`, `find` và `rehash`.
Theo chú thích trong code, tìm và thêm đạt trung bình O(1), xấu nhất O(n) khi mọi khóa rơi vào một ô.

## 2. Thứ tự nên đọc
1. `fnv1a(key)`: băm chuỗi thành số nguyên 32 bit để phân tán các mã gần giống nhau như `SP0001` và `SP0002`.
2. `bucketOf(key, count)`: giữ điều kiện chỉ số ô luôn nằm trong `[0, count - 1]` bằng phép chia lấy dư.
3. `find(key)`: đi dọc danh sách liên kết ở ô `bucketOf(key, buckets_.size())`, trả về `-1` nếu không thấy.
4. `insert(key, slot)`: giữ tính duy nhất của khóa (trả `false` nếu `find(key) != -1`) và kích hoạt băm lại trước khi vượt tải.
5. `rehash(newCount)`: nối lại toàn bộ nút cũ vào mảng `fresh` kích thước mới mà không cấp phát lại nút, giữ không mất khóa khi tăng ô.
6. `longestChain()` và `swap(other)`: hỗ trợ đo độ dài chuỗi dài nhất và đổi nội dung hai bảng an toàn.

## 3. Ví dụ trace tay
Lấy trường hợp `testCollisions` trong [tests/test_hash_table.cpp](../../tests/test_hash_table.cpp) với hàm băm `badHash` luôn trả về `7`.
Khởi tạo `HashTable t(badHash)`: `buckets_` có 16 ô `nullptr`, `size_ = 0`.
1. `t.insert("SP0", 0)`: `find("SP0") == -1`, `(0 + 1) * 4 = 4 <= 16 * 3`, không rehash. `b = 7 % 16 = 7`. `buckets_[7]` thành `[("SP0", 0) -> nullptr]`, `size_ = 1`, trả `true`.
2. `t.insert("SP1", 1)`: `find("SP1") == -1`, `(1 + 1) * 4 = 8 <= 48`. Chèn vào đầu ô 7: `buckets_[7]` thành `[("SP1", 1) -> ("SP0", 0) -> nullptr]`, `size_ = 2`, trả `true`.
3. `t.insert("SP1", 9)`: `find("SP1")` gặp `"SP1"` ở đầu ô 7 và trả về `1` (`!= -1`). Hàm trả `false`, `buckets_[7]` và `size_ = 2` giữ nguyên (E14).
4. `t.find("SP0")`: vào ô 7, qua `("SP1", 1)`, gặp `("SP0", 0)`, trả về `0`.

## 4. Bài tập tự sửa code
1. Đổi điều kiện băm lại trong `insert` từ `* 4 > bucketCount() * 3` thành `size_ > bucketCount()`. Chạy `test_hash_table`: `testRehash` sẽ báo lỗi ở `CHECK(loadOk)`.
2. Xóa dòng `if (find(key) != -1) return false;` trong `insert`. Chạy `test_hash_table`: `testDuplicate` và `testCollisions` sẽ báo lỗi vì mã trùng vẫn chèn được và làm tăng `size()`.
3. Trong `rehash`, bỏ dòng `buckets_.swap(fresh);`. Chạy `test_hash_table`: `testRehash` sẽ báo lỗi vì các khóa trước khi mở rộng không còn tìm thấy.

## 5. Câu hỏi tự kiểm tra
1. Vì sao `insert` kiểm tra `(size_ + 1) * 4 > bucketCount() * 3` thay vì dùng số thực `0.75`?
2. Khi `rehash` chạy, vì sao không thể giữ nguyên chỉ số ô cũ của từng `Node`?
3. Trong `rehash`, `Node` được nối lại bằng con trỏ hay được `new` lại, và điều đó ảnh hưởng gì tới bộ nhớ?
4. Tại sao `HashTable` xóa copy constructor và `operator=`?
5. Khi nào `HashTable` rơi vào trường hợp xấu nhất O(n) dù hệ số tải vẫn dưới `0.75`?
