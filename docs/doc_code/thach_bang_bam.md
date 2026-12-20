# Hướng dẫn đọc code: Bảng băm (Thạch)

## 1. Phần này làm gì
File [src/core/hash_table.h](../../src/core/hash_table.h) cài đặt `HashTable` bằng phương pháp nối chuỗi để ánh xạ mã chuỗi sang chỉ số `slot` (phục vụ MC1).
Các hàm chính gồm `fnv1a`, `insert`, `find` và `rehash`.
Theo chú thích trong code, tìm và thêm đạt trung bình O(1), xấu nhất O(n) khi mọi khóa rơi vào một ô.

## 2. Thứ tự nên đọc
1. `fnv1a(key)`: băm chuỗi thành số nguyên 32 bit để phân tán các mã gần giống nhau như `SP0000001` và `SP0000002`.
2. `bucketOf(key, count)`: giữ điều kiện chỉ số ô luôn nằm trong `[0, count - 1]` bằng phép chia lấy dư.
3. `find(key)`: đi dọc danh sách liên kết ở ô `bucketOf(key, buckets_.size())`, trả về `-1` nếu không thấy.
4. `insert(key, slot)`: từ chối `slot` âm (vì `-1` là giá trị "không tìm thấy" của `find`), giữ tính duy nhất của khóa (trả `false` nếu `find(key) != -1`) và kích hoạt băm lại trước khi vượt tải. Kiểm tra trùng phải nằm trước băm lại để chèn trùng không làm bảng nở ra.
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
1. Đổi điều kiện băm lại trong `insert` từ `(size_ + 1) * 4 > bucketCount() * 3` thành `size_ > bucketCount()`. Chạy `test_hash_table`: `testRehash` báo lỗi ở `CHECK(loadOk)` (hệ số tải vượt 0,75), `testDuplicateAtLoadLimit` báo lỗi ở `CHECK(t.bucketCount() == 32)` vì bảng không mở rộng đúng lúc, và `testRealCodes` báo lỗi ở `CHECK(t.bucketCount() == 262144)` và `CHECK(t.longestChain() == 5)` vì bảng ít ô hơn nên chuỗi dài hơn.
2. Xóa dòng `if (find(key) != -1) return false;` trong `insert`. Chạy `test_hash_table`: `testDuplicate` báo lỗi ở cả ba `CHECK` (`!t.insert("DH1", 9)`, `find("DH1") == 5` vì nút mới nằm đầu chuỗi nên `find` trả về `9`, và `size() == 1`). `testDuplicateAtLoadLimit` và `testEmptyKeyAndNegativeSlot` cũng báo lỗi. `testCollisions` chỉ báo lỗi ở `CHECK(!t.insert(code(50), 1))`, vì test này không kiểm tra `size()`.
3. Trong `rehash`, bỏ dòng `buckets_.swap(fresh);`. Chạy `test_hash_table`: bảng không bao giờ mở rộng thật nên `testRehash` báo lỗi ở `CHECK(loadOk)`, `CHECK(t.bucketCount() > before)` và `CHECK(allFound)` (các khóa đã chèn không còn tìm thấy), đồng thời `testCollisions`, `testRealCodes`, `testDuplicateAtLoadLimit` và `testSwapDifferentHash` cũng báo lỗi.
4. Xóa dòng `if (slot < 0) return false;` trong `insert`. Chạy `test_hash_table`: `testEmptyKeyAndNegativeSlot` báo lỗi ở 6 `CHECK` (dòng 56 đến 61). `insert("A", -1)` lọt vào bảng, nhưng `find("A")` vẫn trả `-1` nên `insert("A", -5)` tưởng chưa có mã và chèn thêm một nút trùng khóa. Sau đó `find("A")` trả `-5`, `size()` là 3, và `insert("A", 0)` bị từ chối vì mã đã có.
5. Đưa `rehash` lên trước dòng `if (find(key) != -1) return false;` trong `insert`. Chạy `test_hash_table`: `testDuplicateAtLoadLimit` báo lỗi ở `CHECK(t.bucketCount() == 16)` vì chèn trùng mà bảng vẫn mở rộng.
6. Xóa dòng `std::swap(hash_, other.hash_);` trong `swap`. Chạy `test_hash_table`: `testSwapDifferentHash` báo lỗi ở `CHECK(ok)` dòng 131 vì mỗi bảng tra khóa bằng hàm băm của bảng kia.

## 5. Câu hỏi tự kiểm tra
1. Vì sao `insert` kiểm tra `(size_ + 1) * 4 > bucketCount() * 3` thay vì dùng số thực `0.75`?
2. Khi `rehash` chạy, vì sao không thể giữ nguyên chỉ số ô cũ của từng `Node`?
3. Trong `rehash`, `Node` được nối lại bằng con trỏ hay được `new` lại, và điều đó ảnh hưởng gì tới bộ nhớ?
4. Tại sao `HashTable` xóa copy constructor và `operator=`?
5. Khi nào `HashTable` rơi vào trường hợp xấu nhất O(n) dù hệ số tải vẫn dưới `0.75`?
