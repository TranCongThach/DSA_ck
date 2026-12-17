# Phân công nhóm

Nộp muộn nhất 23/12/2026. Mục tiêu nội bộ: xong trước 18:00 ngày 23/12. Thiết kế chi tiết ở THIET_KE.md.

## 1. Ai làm gì

| Thành viên | Yêu cầu sở hữu | Code | Test | Phần viết trong D3 | Việc chung |
|---|---|---|---|---|---|
| **Bảo** (leader) | R2 | `engine`: nhận đơn, giữ hàng, hủy, xuất kho, nhập kho; `types.h` | E06-E09, E16, E17, E19-E22 | R2, xung đột yêu cầu, sơ đồ kiến trúc | Tích hợp, duyệt merge |
| **Thạch** | MC1 | `hash_table.h`; sinh dữ liệu giả lập; khung đo thời gian | E01, E14; trùng ô băm; băm lại | MC1 | Đo MC1 |
| **Quân** | MC2 | `indexed_heap.h`: push, top, remove, build | E02, E03; so kết quả với cách quét | MC2, suy giảm hiệu năng (CLO7) | Đo MC2, R2; vẽ biểu đồ |
| **Phong** | R1 | `update` trong heap, `changeUrgency`; `csv_storage` | E04, E05, E18; lưu rồi nạp lại giống hệt | R1, lý do không cần sắp xếp | Ghép file Word |
| **Khang** | R3 | `recent_list.h`; menu dòng lệnh | E10-E13; tăng giảm K | R3 | Kịch bản demo 3 phút |

Năm người có năng lực ngang nhau nên có thể đổi chỗ, miễn là đổi trước trưa 18/12.

## 2. Review chéo (D6) và dự phòng

Người review cũng là người thay khi bạn kia bị kẹt, và phải trả lời được câu hỏi về thành phần đó khi vấn đáp.

Thạch xem heap của Quân. Quân xem engine của Bảo. Bảo xem storage và update của Phong. Phong xem recent_list của Khang. Khang xem hash_table của Thạch.

## 3. Lịch

Bản code đầu do Claude và Antigravity viết ngày 17/12. Vấn đáp không có AI, nên việc chính của mỗi người là **hiểu, tự sửa được và chịu trách nhiệm** phần của mình.

| Ngày | Việc | Xong khi |
|---|---|---|
| **T5 17/12 (tối)** | Họp 30 phút. Bảo tạo repo, đưa bản code đầu lên với ghi chú rõ là AI viết. Nhắn giảng viên xác nhận mốc đo. Kiểm tra đủ 5 bài D1. | Cả nhóm clone được, `.\build.bat test` chạy qua trên máy mình |
| **T6 18/12** | Đọc phần của mình theo `docs/doc_code/`, trace tay ví dụ. Tự viết phân tích thao tác và Q1-Q4. | Giải thích được từng hàm cho người review nghe |
| **T7 19/12** | Làm 3 bài tập tự sửa code. Thay đổi nào tốt hơn bản cũ thì giữ lại và commit bằng tài khoản của mình. | Nháp D3 phần mình |
| **CN 20/12** | Tự thêm ít nhất 2 test cho phần mình. Họp chọn một đoạn code làm AI-audit. | Test qua hết. 22:00 khóa tính năng |
| **T2 21/12** | Đo lại trên máy sẽ demo. Viết D6. Phong bắt đầu ghép Word. | Cả nhóm đọc nháp D3 |
| **T3 22/12** | Hoàn thiện Word và D7. Tập demo và vấn đáp lần 1. Clone sang thư mục mới, build lại. | Bản Word gần cuối |
| **T4 23/12** | Sửa lỗi nhỏ, tập lần 2, đánh giá chéo, đóng gói D9. | Nộp trước 18:00 |

Họp nhanh 15 phút lúc 21:00 mỗi ngày. Mỗi buổi ghi 3 đến 5 dòng vào `docs/bien_ban.md`.

## 4. Nếu trễ thì cắt

Cắt theo thứ tự: giao diện web (mặc định không làm, ghi lý do trong D3), phép đo R2, trang trí menu.
Không được cắt: MC1, MC2, R1-R3, test, phép đo MC1 và MC2 ở hai mốc, D3, D6, D7.

## 5. Rủi ro

| Rủi ro | Cách xử lý |
|---|---|
| Heap và trạng thái đơn lệch nhau sau khi hủy hoặc đổi ưu tiên | Test chạy hàng nghìn thao tác ngẫu nhiên, sau mỗi thao tác so với cách quét toàn bộ |
| Đọc code mà không hiểu | Quá nửa ngày không tiến triển thì báo ngay, người review vào đọc cùng |
| Có người không giải thích được code mình | Tối 22/12 mỗi người trace tay code của mình, không dùng máy và AI |
| Word dồn vào cuối | Nháp D3 phải có từ tối 19/12; Phong chỉ ghép, không viết hộ |
| Khác trình biên dịch giữa các máy | Chốt C++14, thống nhất lệnh build ngay ngày đầu |

## 6. Quy tắc Git và AI

- Mỗi người commit bằng tài khoản của mình, làm trên nhánh riêng, người review duyệt rồi mới merge.
- Gặp lỗi thật thì ghi ngay vào `docs/nhat_ky_debug.md`: hiện tượng, nguyên nhân, cách sửa. Không viết bù về sau.
- D1, D6, D7 và phần biện minh trong D3 tự viết.
- Thiết kế, phân công và bản code đầu do AI viết. Mỗi người khai đúng như vậy trong D7, kèm cách mình đã kiểm chứng. Không ghi là tự viết.
- Commit đầu tiên ghi rõ code do AI tạo. Commit sau của từng người chỉ gồm phần người đó tự sửa.
- Nhóm cần ít nhất một AI-audit: chọn một gợi ý hoặc đoạn code của AI, tự kiểm tra, ghi lại điều phát hiện và đã đổi.

## 7. Câu hỏi vấn đáp phải tự trả lời được

- **Bảo:** Hủy đơn ở giữa heap thì từng bước xảy ra gì? Nếu một bước thất bại thì dữ liệu có lệch không?
- **Thạch:** Khi nào bảng băm chậm thành O(n)? Vì sao không dùng mảng đã sắp và tìm nhị phân?
- **Quân:** Vì sao dựng heap chỉ O(n)? Vì sao xóa giữa heap có thể phải đi lên?
- **Phong:** Hạ mức ưu tiên thì phần tử đi hướng nào? Vì sao storage không được tự tìm đơn ưu tiên?
- **Khang:** R3 khác LRU cache ở đâu? K = 10 thì mảng có tốt hơn không?
- **Cả nhóm:** Nếu cần in toàn bộ đơn theo thứ tự ưu tiên thì thiết kế đổi thế nào?

## 8. Tin nhắn giao việc

**Gửi cả nhóm**
> Nhóm mình nộp trước 18h ngày 23/12 nhé. Đã có bản code đầu do AI viết, test chạy qua. Vấn đáp không được dùng AI nên ai cũng phải hiểu và sửa được phần của mình. Mọi người clone repo, chạy .\build.bat test, rồi đọc README và docs/PHAN_CONG.md trước buổi họp tối nay. Từ mai 21h mỗi ngày họp nhanh 15 phút.

**Thạch**
> Thạch giữ MC1: src/core/hash_table.h, bộ sinh dữ liệu và phần đo. Mai đọc docs/doc_code/thach_bang_bam.md, trace tay lúc băm lại, rồi tự viết Q1-Q4 của MC1. Review heap của Quân.

**Quân**
> Quân giữ MC2: src/core/indexed_heap.h. Mai đọc docs/doc_code/quan_heap.md, trace tay ví dụ 5 đơn trong D2 và ca xóa giữa heap, rồi tự viết Q1-Q4 của MC2. Review engine của Bảo.

**Phong**
> Phong giữ R1 và phần lưu file: hàm update trong heap, changeUrgency, csv_storage. Mai đọc docs/doc_code/phong_doi_uu_tien_va_luu_file.md rồi tự viết Q1-Q4 của R1. Từ thứ Hai ghép file Word, mỗi người tự viết phần mình. Review recent_list của Khang.

**Khang**
> Khang giữ R3 và menu: recent_list.h, menu.cpp. Mai đọc docs/doc_code/khang_danh_sach_va_menu.md rồi tự viết Q1-Q4 của R3, nhớ nêu khác LRU cache chỗ nào. Sau đó soạn kịch bản demo 3 phút với .\build.bat demo. Review bảng băm của Thạch.

**Bảo**
> Bảo giữ R2, engine.cpp và phần xung đột yêu cầu. Mai đọc docs/doc_code/bao_engine.md, trace tay lúc hủy đơn ở giữa heap, rồi tự viết Q1-Q4 của R2. Lo thêm repo và duyệt merge. Review phần lưu file và update của Phong.

**Gửi giảng viên**
> Dạ em chào thầy, nhóm em làm đề tài kho hàng và xử lý đơn hàng thương mại điện tử. Nhóm em dự kiến đo hiệu năng ở hai mốc 10.000 và 100.000 bản ghi: MC1 tính theo số sản phẩm và số đơn được tra cứu, MC2 tính theo số đơn đủ điều kiện chờ xử lý. Thầy xem giúp em mức này đã phù hợp chưa ạ. Em cảm ơn thầy.
