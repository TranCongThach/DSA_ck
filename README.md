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

## Cây thư mục
```text
DSA_CK/
├── README.md            hướng dẫn chạy
├── report.md            đã làm gì, vì sao chọn như vậy
├── build.bat            build, test, demo, đo
├── src/
│   ├── main.cpp         nạp dữ liệu rồi mở menu
│   ├── core/            TẦNG DSA: bảng băm, heap, danh sách liên kết, engine
│   ├── storage/         TẦNG LƯU TRỮ: đọc và ghi CSV
│   └── ui/              TẦNG GIAO DIỆN: menu dòng lệnh
├── tests/               8 bộ test, gồm E01-E22 và test ngẫu nhiên
├── bench/               chương trình đo, sinh dữ liệu, vẽ biểu đồ
│   └── results/         số đo thật và biểu đồ, không sửa tay
├── data/mau/            dữ liệu demo
├── docs/
│   ├── de_bai/          đề bài và D2
│   ├── THIET_KE.md      thiết kế, so sánh phương án
│   ├── PHAN_CONG.md     việc từng người, lịch
│   ├── D3/              báo cáo thiết kế (Word) và sơ đồ
│   ├── D4.md            đối chiếu mã nguồn với yêu cầu, việc còn phải làm
│   └── doc_code/        tài liệu tự đọc code cho từng người
```
