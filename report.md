# Đã làm gì và vì sao

Cập nhật 21/12/2026. Bản code đầu do AI (Claude, Antigravity) viết. File này để cả nhóm nắm lý do của từng lựa chọn, **không thay cho D3**: phần biện minh trong D3 mỗi người tự viết.

## 1. Tình trạng

| Phần | Trạng thái |
|---|---|
| MC1, MC2, R1, R2, R3 | Chạy được, có test |
| Trường hợp biên E01-E22 | Có test, trừ phần K không phải số nguyên (E12) được chặn ở menu |
| Lưu và nạp CSV, menu | Chạy được |
| Đo hiệu năng ở 10.000 và 100.000 | Đã đo, số thật ở `bench/results/`. Có thêm một lần đo bổ sung từ mốc 1.000 |
| D3 | `docs/D3/D3.docx`. Đã có MSSV và đủ 5 ô biện minh cá nhân |
| D1, D6, D7 | Nằm trong hồ sơ cá nhân của từng người, không để trong repo này |

## 2. Các quyết định

| Quyết định | Lý do | Phương án bị loại | Khi nào thì sai |
|---|---|---|---|
| MC1 dùng bảng băm nối chuỗi | Mọi nghiệp vụ đều bắt đầu bằng tra mã; không cần thứ tự theo mã | Mảng sắp xếp và tìm nhị phân: thêm đơn phải dời phần tử, O(n) | Cần tìm theo khoảng mã hoặc tiền tố |
| MC2, R1, R2 dùng bảng băm kết hợp heap có lưu vị trí | R1 và R2 nhận mã đơn, MC2 cần thứ tự ưu tiên: hai khóa khác nhau. Bảng băm lo mã, heap lo ưu tiên, bảng vị trí nối hai bên | Cây cân bằng: giữ thứ tự toàn bộ trong khi chỉ cần đơn đầu. Heap xóa trễ: rác tăng khi hủy nhiều | Cần in cả danh sách đơn theo thứ tự ưu tiên |
| R3 dùng danh sách liên kết đôi | Đưa một sản phẩm lên đầu không phải dời các mục khác, K đổi được khi đang chạy | Mảng dời phần tử: O(K) mỗi lần | K nhỏ và cố định thì mảng đơn giản hơn |
| Không sắp xếp dữ liệu khi nạp | Bảng băm không cần thứ tự; heap dựng từ mảng trong O(n), rẻ hơn sắp xếp | Merge sort rồi tìm nhị phân | Có yêu cầu duyệt theo thứ tự |
| 3 mức khẩn cấp: Thường, Gấp, Khẩn cấp | D2 chỉ nêu ví dụ hai mức; ba mức đủ để nhân viên nâng hoặc hạ dần | Thang điểm tự do: mỗi người chấm một kiểu | Cửa hàng có quy định mức riêng |
| MC2 xét lần lượt: mức khẩn cấp cao hơn, hạn sớm hơn, đặt sớm hơn, mã nhỏ hơn | Giữ quy tắc của D2; mã là duy nhất nên không bao giờ hòa | Xét hạn giao trước: R1 chỉ còn tác dụng giữa các đơn trùng hạn | Đơn khẩn cấp vào liên tục làm đơn Thường chờ lâu; khi đó nhân viên phải nâng mức bằng R1 |
| Đo ở 10.000 và 100.000 | Đúng D2 và mức tối thiểu ở mục 5.3 của đề; cách nhau 10 lần nên phân biệt được O(n) với O(1), O(log n) | Một mốc duy nhất: không thấy được tốc độ tăng | Kho thật lớn hơn 100.000 bản ghi nhiều lần: phải đo lại ở mốc lớn hơn |
| Gộp dòng trùng sản phẩm trong một đơn | Kho còn 5, hai dòng mỗi dòng 3 đều qua nếu kiểm tra riêng, tổng lại là 6 | Từ chối đơn: bắt nhân viên nhập lại | |
| Nhập kho không tự giữ hàng cho đơn chờ | D2 mục 6.1 để nhân viên chọn đơn cần kiểm tra lại | Tự giữ theo thứ tự chờ | Muốn tự động hóa thì cần thêm yêu cầu mới |
| Thời gian chính xác đến phút | Khớp dữ liệu trong D2 | Thêm giây | Nhiều đơn cùng phút, cùng mức, cùng hạn: khi đó xét theo mã đơn, không theo thứ tự đặt |
| Lưu bằng CSV | Đề bài chỉ cần nạp và lưu; mở được bằng Excel để kiểm tra | SQLite: dễ lỡ dùng SQL trả lời thay tầng DSA | |
| Có thêm giao diện web bên cạnh menu dòng lệnh | Không bắt buộc, giúp demo dễ theo dõi; gọi cùng Engine C++ và chỉ dùng thư viện chuẩn của Python | Chỉ dùng menu dòng lệnh: vẫn được giữ để demo và chạy test | |

**Điểm phải sửa so với D2:** cặp xung đột MC2 - R2 chưa chặt, vì cây cân bằng làm được cả hai trong O(log n) khi đã biết khóa ưu tiên. Xung đột thật là giữa tra theo **mã đơn** và sắp theo **độ ưu tiên**. 8 điểm cần chỉnh nằm ở mục 1 của `docs/THIET_KE.md`.

## 3. Kết quả đo

Intel Core i7-13620H, RAM 16 GB, g++ 6.3.0 32 bit, `-O2`. Trung vị của 5 tiến trình, mỗi tiến trình 3 lượt. Thời gian cho một thao tác.

| Thao tác | Cách làm | 10.000 | 100.000 | Tăng |
|---|---|---|---|---|
| MC1 tra sản phẩm | bảng băm | 18,7 ns | 24,2 ns | 1,3 lần |
| | quét | 34,9 µs | 350,8 µs | 10,1 lần |
| MC1 tra đơn | bảng băm | 20,0 ns | 23,2 ns | 1,2 lần |
| | quét | 34,4 µs | 337,8 µs | 9,8 lần |
| MC2 xem đơn kế tiếp | heap | 1,4 ns | 1,4 ns | không đổi |
| | quét | 36,5 µs | 400,4 µs | 11,0 lần |
| MC2 lấy đơn kế tiếp ra | heap | 0,74 µs | 1,01 µs | 1,4 lần |
| | quét | 35,4 µs | 394,2 µs | 11,1 lần |
| R2 hủy đơn theo mã | bảng băm + heap | 227 ns | 382 ns | 1,7 lần |
| | quét | 38,4 µs | 330,4 µs | 8,6 lần |

Biểu đồ: `bench/results/bieu_do.png`. Lần đo bổ sung ở ba mốc 1.000, 10.000 và 100.000 nằm ở `bench/results/ket_qua_ba_moc.csv`.

**Đọc kết quả:**
- Dữ liệu tăng 10 lần, quét tuyến tính tăng 8,6 đến 11,1 lần, đúng với O(n). Bảng băm gần như không đổi, đúng với O(1) trung bình.
- Lấy đơn ra khỏi heap tăng 1,4 lần. Theo O(log n) thì tỷ lệ là log 100.000 / log 10.000 = 1,25. Phần dư có thể do cache, chưa đo riêng.

**Đã sửa cách đo (bản trước có ba điểm chưa tốt):**

| Vấn đề | Cách sửa | Kết quả |
|---|---|---|
| MC2 quét lặp lại một mảng gần như giữ nguyên. CPU nhiều khả năng đoán trước được các lệnh `if` khi mảng nhỏ, nên mốc 10.000 nhanh giả | Xáo mảng trước mỗi lần quét, ngoài giờ đo | 10.000: 15,2 thành 35,4 µs. Tăng 24 lần còn 11,1 lần |
| R2 tính cả việc thêm lại đơn | Chỉ đo tìm và gỡ | Đúng tên thao tác hủy |
| R2 lệch hơn 20% giữa hai lần chạy, nhưng 5 lượt trong một lần chạy không cho thấy | Lấy trung vị của 5 tiến trình riêng | 353 đến 402 ns ở 100.000 |

Sửa điểm đầu làm heap trông lợi hơn ở mốc 10.000 (48 lần thay vì 21 lần). Mốc 100.000 gần như không đổi. Danh sách đơn thật thay đổi giữa các lần xem, nên cách đo mới sát thực tế hơn.

**Giới hạn của phép đo:**
- MC2 và R2 chỉ đo cấu trúc dữ liệu, chưa gồm trừ kho, trả hàng giữ và đổi trạng thái đơn.
- R2 vẫn dao động theo lần chạy. Nên nói "vài trăm ns".
- Số đo chỉ đúng cho máy này. Đo lại trên máy sẽ demo và tắt chương trình khác.

## 4. Kiểm tra thế nào

- 8 bộ test, gồm 30.000 thao tác ngẫu nhiên so với một mô hình viết riêng chỉ dùng cách quét.
- Ngày 17/12, cố ý cài 14 lỗi vào bản sao của phần lõi: bộ test bắt được cả 14.
- Ngày 18/12 và 20/12, cài thêm 15 rồi 12 lỗi vào riêng bảng băm: test bắt 11 và 8. Các lỗi lọt làm chương trình chạy sai nay đều có test. Lỗi quên giải phóng nút thì test vẫn chưa bắt được, vì bộ test không đo bộ nhớ.
- Một agent AI khác soát lại toàn bộ, nêu 10 điểm. 9 điểm đã sửa; điểm còn lại (thời gian theo phút) giữ nguyên và ghi rõ ở mục 2.

Các lỗi đáng kể đã tìm ra và sửa:

| Lỗi | Cách sửa |
|---|---|
| File đang mở trong Excel thì lưu bị trộn dữ liệu mới và cũ | Kiểm tra trước, thất bại thì trả lại cả 4 file |
| Tắt máy giữa lúc lưu có thể mất dữ liệu | Lần nạp sau tự khôi phục bản trước và báo cho người dùng |
| `build.bat` báo "TEST QUA" khi một test bị crash | Kiểm tra mọi mã thoát khác 0 |
| Đo trên 4.096 mã lặp lại nên nằm sẵn trong cache, số đẹp hơn thực tế | Dùng hơn 130.000 truy vấn |
| Số đo lệch 2 lần giữa các lượt | Ghim chương trình vào một nhân CPU. Các lượt đo bị nhiễu đã bỏ |

Đây là lỗi và cách sửa của AI. Nhật ký debug và AI-audit của nhóm phải là việc nhóm tự làm; có thể chọn một dòng ở trên, tự tái hiện rồi ghi lại.

## 5. Việc tiếp theo của nhóm

1. Chạy `.\build.bat test` trên máy sẽ demo và trên máy của từng người.
2. Mỗi người trace tay và tự sửa code phần mình theo `docs/doc_code/`.
3. Tập demo và vấn đáp, nộp trước 18:00 ngày 23/12. Lịch từng ngày ở `docs/PHAN_CONG.md`.
