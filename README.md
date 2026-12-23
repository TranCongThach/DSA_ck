# Hệ thống kho hàng và xử lý đơn hàng

Đồ án nhóm môn Cấu trúc dữ liệu và Giải thuật (DASA230179). C++14, không dùng thư viện ngoài.

Phần mềm cho nhân viên kho của một cửa hàng thương mại điện tử. Hệ thống lưu sản phẩm và đơn hàng, giữ hàng cho đơn đã xác nhận và trả lời nhanh các câu hỏi vận hành.

| Mã | Yêu cầu | Cấu trúc tự cài |
|---|---|---|
| MC1 | Tra cứu sản phẩm, đơn hàng theo mã | Bảng băm nối chuỗi |
| MC2 | Đơn cần xử lý tiếp theo | Heap nhị phân có lưu vị trí |
| R1 | Đổi mức khẩn cấp của đơn đang chờ | Bảng băm + heap |
| R2 | Hủy đơn, trả lại hàng đã giữ | Bảng băm + heap |
| R3 | K sản phẩm biến động tồn kho gần nhất | Danh sách liên kết đôi |

Nhóm: Thạch, Quân, Bảo (nhóm trưởng), Phong, Khang.

Từng thành viên đọc, kiểm chứng và chỉnh sửa phần mình phụ trách; chi tiết khai trong nhật ký AI (D7).

## Chạy thử
Cần g++ (MinGW trên Windows). Mở terminal tại thư mục này:

| Lệnh | Việc |
|---|---|
| `.\build.bat test` | Build và chạy 8 bộ test |
| `.\build.bat demo` | Chạy chương trình với dữ liệu mẫu (ví dụ 5 đơn trong D2) |
| `.\build.bat app` | Chỉ build `build\kho_hang.exe` |
| `.\build.bat bench` | Đo hiệu năng, ghi vào `bench/results/` (khoảng 5 phút, nên tắt chương trình khác) |

`demo` dùng thư mục riêng `data/demo` và đặt lại dữ liệu mẫu mỗi lần chạy. Chạy `build\kho_hang.exe` bình thường thì dữ liệu nằm ở `data/run`.

## Giao diện web

Máy demo cần g++ hỗ trợ C++14 và Python 3.9 trở lên. Từ thư mục gốc, chạy `python3 web.py` trên Linux hoặc `py -3 web.py` trên Windows. Chờ biên dịch xong rồi mở [http://127.0.0.1:8765](http://127.0.0.1:8765). Dùng Ctrl+C để dừng. Không cần cài gói pip hay npm.

Để kiểm tra cầu nối C++ với bản sao dữ liệu tạm, chạy `python3 -B tests/test_web.py` trên Linux hoặc `py -3 -B tests/test_web.py` trên Windows.

Web dùng riêng thư mục `data/run/web`. Lần đầu chạy, chương trình sao chép dữ liệu từ `data/mau`. Mỗi thay đổi thành công được lưu ngay vào bốn tệp CSV. Trang **Dữ liệu CSV** cho tải từng tệp và khôi phục bộ mẫu sau khi xác nhận. Khôi phục sẽ ghi đè kho web. Không mở kho này bằng một tiến trình ghi khác cùng lúc.

* **Ctrl+K** tìm đơn hoặc sản phẩm. Nhập đúng mã và nhấn Enter để tra cứu qua bảng băm trong Engine.
* **Hàng đợi xử lý** hiển thị thứ tự từ heap tạm dựng bằng dữ liệu của các đơn chờ xử lý. Chọn **Xem đơn tiếp theo** để xem kết quả của `Engine::nextOrder`. Mở chi tiết để đổi ưu tiên, hủy hoặc xuất kho.
* **Đơn hàng** cho tạo đơn gồm nhiều dòng. Với đơn đang chờ hàng, nhập đủ hàng rồi chọn **Kiểm tra lại**.
* **Biến động kho** hiển thị những sản phẩm vừa nhập hoặc xuất kho và cho đổi K.
* **Benchmark** đọc hai bộ số liệu trong `bench/results`. Muốn đo lại, dùng lệnh đo riêng của nhóm.

### Cách kết nối

`web.py` chỉ lắng nghe trên máy cục bộ, phục vụ tệp tĩnh và chuyển lệnh tuần tự cho một tiến trình `web_bridge` qua stdin và stdout. C++ xử lý nghiệp vụ bằng Engine và lưu bằng csv_storage như bản console. Tra cứu chính xác dùng lệnh riêng. Để đơn giản hóa demo, lúc tải trang và sau khi ghi, web lấy toàn bộ dữ liệu và danh sách ưu tiên. Thời gian hiển thị trang bao gồm sao chép và truyền dữ liệu, không dùng để đo độ phức tạp của MC2.

Giao diện dùng logo trong `src/ui/refs`, biểu tượng Lucide, phông Be Vietnam Pro và JetBrains Mono lưu cục bộ. Giấy phép đi kèm trong `src/ui/web` và `src/ui/web/fonts`.

## Cây thư mục
```text
DSA_CK/
├── README.md            hướng dẫn chạy
├── report.md            đã làm gì, vì sao chọn như vậy
├── build.bat            build, test, demo, đo
├── web.py               khởi chạy web cục bộ và biên dịch cầu nối C++
├── src/
│   ├── main.cpp         nạp dữ liệu rồi mở menu
│   ├── core/            TẦNG DSA: bảng băm, heap, danh sách liên kết, engine
│   ├── storage/         TẦNG LƯU TRỮ: đọc và ghi CSV
│   └── ui/              TẦNG GIAO DIỆN: menu dòng lệnh, web và web_bridge.cpp
├── tests/               8 bộ test, gồm E01-E22 và test ngẫu nhiên
├── bench/               chương trình đo, sinh dữ liệu, vẽ biểu đồ
│   └── results/         số đo thật và biểu đồ, không sửa tay
├── data/mau/            dữ liệu demo
├── docs/
│   ├── de_bai/          đề bài và D2
│   ├── THIET_KE.md      thiết kế, so sánh phương án
│   ├── PHAN_CONG.md     việc từng người, lịch
│   ├── D3/              báo cáo thiết kế (Word) và sơ đồ
│   └── doc_code/        tài liệu tự đọc code cho từng người
```
