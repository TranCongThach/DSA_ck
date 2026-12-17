# Thiết kế hệ thống kho hàng và đơn hàng (đã duyệt 17/12/2026)

Ngày 17/12/2026. Đây là nguyên liệu cho D3, chưa phải D3. Phần biện minh của từng yêu cầu do người phụ trách tự viết.

## 1. Các điểm cần sửa trong D2

Nếu D2 đã nộp thì giữ nguyên bản cũ và ghi các thay đổi này vào đầu D3, mục "Điều chỉnh so với D2".

| # | Vị trí | Vấn đề | Câu sửa đề xuất |
|---|---|---|---|
| 1 | Mục 8 | Cặp MC2 - R2 chưa đủ là xung đột. Cây cân bằng sắp theo độ ưu tiên lấy được đơn đứng đầu và xóa được đơn bất kỳ khi đã biết khóa ưu tiên, đều O(log n). | "R1 và R2 nhận vào mã đơn, còn MC2 cần thứ tự theo độ ưu tiên. Đây là hai khóa khác nhau. Cấu trúc tổ chức theo mã đơn phải quét toàn bộ để tìm đơn ưu tiên nhất; cấu trúc tổ chức theo độ ưu tiên phải quét toàn bộ để tìm một đơn khi chỉ biết mã." |
| 2 | Mục 5.3 | R3 dễ bị hỏi là có chép LRU cache của Chương 16 không. | Thêm: "Danh sách này là nhật ký kiểm kê, không phải bộ nhớ đệm. Tra cứu sản phẩm không làm đổi thứ tự, chỉ nhập và xuất kho mới đổi. Một lần xuất đơn có thể cập nhật nhiều sản phẩm. Nhân viên đổi được K khi hệ thống đang chạy." |
| 3 | Mục 3.1, "Thời gian cập nhật" | Nhắc đến điều chỉnh giá và hoàn trả, trong khi bản ghi không có giá và hoàn tác nằm ngoài phạm vi. | "Thời điểm tồn kho thực tế thay đổi gần nhất, hiển thị kèm danh sách R3." |
| 4 | Mục 3.3 | Chưa nói khi một đơn ghi cùng sản phẩm ở hai dòng. Còn 5 cái, đơn có hai dòng mỗi dòng 3 cái: kiểm tra từng dòng đều đạt nhưng tổng là 6. | "Các dòng trùng mã sản phẩm trong một đơn được gộp thành một dòng trước khi kiểm tra tồn kho." |
| 5 | Mục 5.3 | Xuất một đơn nhiều sản phẩm thì thứ tự trong danh sách gần đây chưa rõ. | "Các sản phẩm được cập nhật theo thứ tự dòng trong đơn, dòng cuối đứng đầu danh sách." |
| 6 | Mục 4.2 | Chưa liệt kê có bao nhiêu mức khẩn cấp. Câu cuối vẫn ghi "cần được nhóm xác nhận". | "Có 3 mức: 1 Thường, 2 Gấp, 3 Khẩn cấp." Bỏ câu cuối sau khi nhóm chốt. |
| 7 | Mục 5.1 | "Nhân viên có thẩm quyền" kéo theo chức năng phân quyền mà hệ thống không có. | Đổi thành "Nhân viên". |
| 8 | Mục 7 | Thiếu trường hợp biên. | Thêm E18: đổi ưu tiên đơn đang chờ hàng, từ chối. E19: đơn có dòng trùng sản phẩm, gộp dòng. E20: nhập kho số lượng không dương, từ chối. E21: đơn chứa mã sản phẩm không tồn tại, từ chối cả đơn. E22: hạn giao trước thời điểm đặt, từ chối. |

## 2. Phân tích thao tác trước khi chọn cấu trúc

| Yêu cầu | Đầu vào | Thao tác chủ đạo | Cần thứ tự? (Q1) | Khóa và tải (Q2) |
|---|---|---|---|---|
| MC1 | mã SP hoặc mã đơn | tìm đúng một bản ghi; mọi nghiệp vụ khác đều gọi lại thao tác này | Không | Chuỗi, duy nhất. Đọc nhiều, thêm vừa, không xóa |
| MC2 | không có | xem đơn đứng đầu, lấy ra khi xuất kho | Chỉ cần phần tử đứng đầu, không cần duyệt cả dãy | (mức khẩn cấp, hạn giao, giờ đặt, mã đơn) |
| R1 | mã đơn, mức mới | định vị đơn theo mã rồi đổi chỗ trong thứ tự ưu tiên | Có, giữ đúng phần tử đứng đầu | Hai khóa: mã đơn và độ ưu tiên |
| R2 | mã đơn | định vị đơn theo mã, loại khỏi thứ tự ưu tiên, trả hàng giữ | Có, giữ đúng phần tử đứng đầu | Hai khóa như R1 |
| R3 | mã SP vừa nhập hoặc xuất | đưa lên đầu, bỏ mục cuối khi quá K | Thứ tự theo lần biến động | Cập nhật sau mỗi lần nhập/xuất |

Chưa có số liệu thật về tỷ lệ đọc/ghi. D3 phải ghi rõ đây là giả định.

## 3. Ba phương án cho MC2 + R1 + R2

| | A. Bảng băm + heap có lưu vị trí | B. Bảng băm + cây cân bằng | C. Bảng băm + heap xóa trễ |
|---|---|---|---|
| Xem đơn kế tiếp | O(1) | O(log n), hoặc O(1) nếu lưu con trỏ nhỏ nhất | Phải bỏ phần tử cũ trước, O(log n) trung bình dồn |
| Hủy / đổi ưu tiên | O(log n) sau khi tìm theo mã | O(log n) sau khi tìm theo mã | Hủy O(1), đổi ưu tiên phải chèn bản mới O(log n) |
| Dựng lại khi nạp file | O(n) | O(n log n) nếu chèn lần lượt | O(n) |
| Được thêm | Gọn, dễ trace khi vấn đáp | Duyệt được toàn bộ đơn theo thứ tự | Code heap ngắn nhất |
| Phải trả | Mỗi lần đổi chỗ phải cập nhật bảng vị trí | Tự cài phép xoay cây, dễ sai trong 6 ngày | Phần tử rác tích lại khi hủy nhiều |

**Đề xuất: A.** MC2 chỉ cần đơn đứng đầu nên không phải trả chi phí giữ thứ tự toàn phần như B. C kém phù hợp vì hủy và đổi ưu tiên là hai yêu cầu chính, rác sẽ tăng theo đúng thao tác hệ thống làm nhiều.

**A không còn đúng khi:** nhân viên cần xem cả danh sách đơn theo thứ tự ưu tiên, hoặc lọc đơn theo khoảng hạn giao. Khi đó B hợp lý hơn.

## 4. Lựa chọn cho từng yêu cầu

| Yêu cầu | Chọn | Chi phí | Đánh đổi (Q3, Q4) | Điều kiện làm lựa chọn sai |
|---|---|---|---|---|
| MC1 | Bảng băm nối chuỗi, **tự cài** | Trung bình O(1), xấu nhất O(n) | Không duyệt được theo thứ tự mã; tốn thêm bộ nhớ cho ô trống và con trỏ; có lúc phải băm lại toàn bộ | Cần tìm mã theo khoảng hoặc tiền tố, hoặc cần bảo đảm thời gian ở trường hợp xấu nhất |
| MC2, R1, R2 | Heap nhị phân có lưu vị trí, **tự cài**, đi cùng bảng băm của MC1 | Xem O(1); xóa, đổi O(log n) xấu nhất; thêm O(log n) trung bình dồn | Giữ hai cấu trúc đồng bộ | Mục 3 |
| R3 | Danh sách liên kết đôi, **tự cài**, tìm nút qua chỉ số sản phẩm | Cập nhật O(1) trung bình dồn; xem O(K) | Thêm hai con trỏ mỗi nút | K nhỏ và cố định (khoảng vài chục): mảng dời phần tử O(K) đơn giản hơn và có thể nhanh hơn |

Heap là cấu trúc phân cấp dùng làm minh chứng CLO7. Heap luôn là cây gần đầy nên chiều cao giữ ở mức log n. Cây tìm kiếm thường thì suy biến thành dãy khi dữ liệu chèn vào đã sắp sẵn, ví dụ đơn được thêm theo hạn giao tăng dần.

**Sắp xếp và chia để trị:** không dùng. Bảng băm không cần dữ liệu đã sắp, còn heap dựng từ mảng trong O(n), rẻ hơn sắp xếp O(n log n). Đề bài mục 6.3 cho phép điều này nếu D3 giải thích rõ.

**Câu hỏi khó có thể gặp:** "Cây cân bằng theo mã đơn, mỗi nút lưu thêm đơn ưu tiên nhất trong cây con thì sao?" Cách đó làm được cả hai việc trong O(log n), nhưng là cấu trúc mở rộng ngoài danh sách đã học và khó cài hơn. Vì vậy D3 nên viết "không có cấu trúc đơn lẻ nào **đã học**", không viết "không tồn tại".

## 5. Kiến trúc và file

```text
Presentation   src/ui/        menu dòng lệnh, nhập và in kết quả
      |
DSA Core       src/core/      types.h  hash_table.h  indexed_heap.h
      |                       recent_list.h  engine.h/.cpp
Persistence    src/storage/   csv_storage.h/.cpp  (chỉ load và save)

tests/   bench/   data/   docs/   build.bat
```

| Yêu cầu | Nơi thực thi |
|---|---|
| MC1 | hash_table.h, gọi qua engine |
| MC2 | indexed_heap.h: top |
| R1 | indexed_heap.h: update, engine: changeUrgency |
| R2 | indexed_heap.h: remove, engine: cancelOrder |
| R3 | recent_list.h, engine gọi sau restock và shipOrder |

Bản ghi nằm trong hai mảng động (sản phẩm, đơn hàng) và không bị xóa. "slot" là chỉ số của bản ghi trong mảng. Bảng băm đổi mã thành slot; heap và danh sách gần đây chỉ làm việc với slot.

## 6. Interface phải chốt trước khi chia việc

```text
PriorityKey   { urgency, deadline, placedAt, orderId }
before(a, b)  a được xử lý trước b?

HashTable     insert(key, slot) -> bool      false nếu trùng mã
              find(key) -> slot              -1 nếu không có

IndexedHeap   push(slot, key)                top() -> slot, -1 nếu rỗng
              remove(slot) -> bool           update(slot, newKey) -> bool
              build(danh sách slot + key)    size()

RecentList    touch(slot)                    setLimit(k) -> bool
              items() -> danh sách slot, mới nhất trước

Engine        addProduct  restock  findProduct
              placeOrder  retryOrder  findOrder
              nextOrder  changeUrgency  cancelOrder  shipOrder
              recentProducts  setRecentLimit
              exportState  importState

Status        Ok | NotFound | Duplicate | InvalidInput | NotAllowed
```

Quy ước:
- Thời gian lưu dạng số nguyên 64 bit YYYYMMDDHHMM, so sánh trực tiếp được. Chính xác đến phút: hai đơn đặt trong cùng một phút, cùng mức và cùng hạn thì xét theo mã đơn. Số lượng dùng long long.
- Mọi thao tác kiểm tra hết điều kiện rồi mới sửa dữ liệu. Thao tác bị từ chối không để lại thay đổi nào.
- Khi xóa khỏi giữa heap, phần tử thế chỗ có thể phải đi lên hoặc đi xuống. Test phải phủ cả hai hướng.
- Nạp file: storage chỉ đọc bản ghi. Engine tự dựng bảng băm, heap và tính lại lượng hàng giữ từ các đơn chờ xử lý; nếu lệch với file thì báo lỗi.
- Lưu 4 file: products.csv, orders.csv, order_items.csv, recent.csv (K và thứ tự danh sách). Tên sản phẩm không chứa dấu phẩy hoặc xuống dòng.

## 7. Trình biên dịch và đo hiệu năng

Kiểm tra trên máy chạy đo: g++ 6.3.0 (MinGW.org), bản 32 bit, không có CMake.
- Dùng `-std=c++14 -O2 -Wall -Wextra`. Bản này không có `<optional>`.
- `steady_clock` trên máy này nhảy từng nấc khoảng 1 ms. Đo từng thao tác sẽ ra 0 hoặc số vô nghĩa. Dùng `QueryPerformanceCounter` và đo theo lô, mỗi lô tối thiểu 100 ms, rồi chia cho số thao tác.

| Phép đo | So với | Mốc |
|---|---|---|
| MC1: tra mã ngẫu nhiên, có mã tồn tại và không tồn tại | quét tuyến tính | 10.000 và 100.000 sản phẩm; tương tự với đơn |
| MC2: xem đơn kế tiếp; lấy 1.000 đơn kế tiếp ra liên tục | quét tìm đơn ưu tiên nhất | 10.000 và 100.000 đơn **đủ điều kiện** |
| R2: hủy đơn ngẫu nhiên theo mã | quét mảng không sắp để tìm mã | như MC2 |

Mỗi phép đo chạy ít nhất 5 lần, lấy trung vị, ghi seed, CPU, RAM và lệnh biên dịch. Cách quét chậm được chạy ít thao tác hơn, so sánh bằng thời gian trên mỗi thao tác. Mọi số trong báo cáo lấy từ một máy.
