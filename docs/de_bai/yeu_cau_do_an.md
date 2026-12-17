
Yêu cầu Đồ án nhóm (Group Project)
Học phần Cấu trúc Dữ liệu và Giải thuật — Data Structures and Algorithms (DASA230179)
Thông tin	Nội dung
Trọng số	50% điểm học phần
Số thành viên mỗi nhóm	4–5 sinh viên
Phạm vi kiến thức	Chương 1–16 của giáo trình
Giảng viên	Bao Vu Dinh (T-Bao)
Ngày ban hành	27/08/2026
Đây là phần đánh giá quan trọng nhất của học phần: một nhiệm vụ tích hợp (integrative performance task), dùng nhiều kiến thức, kỹ năng mà các em học từ Chương 1 đến Chương 16. Cả nhóm nên đọc hết tài liệu trước khi bắt tay vào làm.

Tóm tắt
Làm gì? Xây một "records-and-decision engine" cho một lĩnh vực do nhóm tự chọn: phần mềm lưu một tập bản ghi lớn dần theo thời gian và trả lời nhanh các câu hỏi vận hành về tập đó (Mục 2).
Yêu cầu chức năng: 2 yêu cầu chung cho mọi nhóm (MC1, MC2), thêm 2–3 yêu cầu nhóm tự lựa chọn, và ít nhất 1 cặp yêu cầu xung đột nhau (Mục 5).
Phân tích trước, chọn cấu trúc sau. Mọi lựa chọn phải đi qua quy trình Q1–Q4 của Chương 16 (Mục 6.1). Nêu tên cấu trúc trước khi phân tích là bị trừ điểm (Mục 18).
Tự cài đặt: ít nhất 2 cấu trúc dữ liệu tự viết từ đầu, và phải là những cấu trúc thực sự trọng tâm trong thiết kế (Mục 6.2).
Kiến trúc 3 tầng: presentation, DSA core, persistence. Tầng persistence chỉ được nạp và lưu dữ liệu, không được trả lời truy vấn (Mục 7).
Đo hiệu năng: mặc định tối thiểu 10.000 bản ghi, đo ở 2 mốc quy mô cách nhau ít nhất 10 lần (Mục 5.3).
Bảo vệ cá nhân: không có AI, không có hỗ trợ từ bạn cùng nhóm (Mục 14).
Các mốc chính: Ngày 5, 7, 12, 13 và 14–15 (Mục 13).

Mục lục
Mục đích của đồ án
Đề bài / kịch bản — 2.1 Bối cảnh · 2.2 Danh sách lĩnh vực · 2.3 Đề xuất lĩnh vực riêng
Chuẩn đầu ra liên quan (CLO)
Nhiệm vụ bắt buộc
Yêu cầu chức năng và kỹ thuật — 5.1 MC1 & MC2 · 5.2 Yêu cầu tự lựa chọn · 5.3 Bằng chứng hiệu năng · 5.4 Yêu cầu xung đột
Kiến thức DSA bắt buộc sử dụng — 6.1 Khung Chương 16 · 6.2 Cấu trúc & tự cài đặt · 6.3 Giải thuật · 6.4 Ngoài phạm vi
Kiến trúc 3 tầng — 7.1 Presentation · 7.2 DSA Core · 7.3 Persistence
Web-based visualization
Sản phẩm bàn giao (D1–D9)
Vai trò nhóm và hợp tác
Cơ chế đánh giá cá nhân
Quy định sử dụng AI
Mốc thời gian
Trình bày và bảo vệ
Tiêu chí đánh giá và rubric
Bảng ánh xạ CLO — minh chứng
Kiến thức – Kỹ năng – Thái độ
Những lối tắt không được chấp nhận
Checklist nộp bài

1. Mục đích của đồ án
   Mỗi quiz hay bài lab trong học phần chỉ kiểm tra một kỹ năng riêng lẻ: quiz này kiểm tra phân tích độ phức tạp, lab kia kiểm tra một cách cài đặt. Đồ án thì ngược lại. Các em nhận một bài toán, và muốn giải được thì phải đi đủ năm bước:

Mô hình hóa bài toán;
So sánh các lựa chọn thực sự khác nhau;
Cài đặt một giải pháp;
Đo hiệu năng của giải pháp đó;
Bảo vệ kết quả: ví dụ là trả lời câu hỏi "Tại sao không chọn cách khác?"
Năm bước này cũng là cấu trúc của CLO8, chuẩn đầu ra capstone của học phần. Vì vậy đồ án là minh chứng chính cho CLO8 (xem Mục 3).

Lưu ý: Đây không phải bài tập kiểu "hãy cài đặt cấu trúc dữ liệu X". Đề bài không nêu tên cấu trúc nào cả. Việc của các em là đọc mô tả bài toán, tự phân tích access pattern, so sánh các cấu trúc đã học, rồi chọn, kèm theo việc giải thích và bảo vệ được lựa chọn đó.

↑ Về mục lục

2. Đề bài / kịch bản

2.1 Bối cảnh
Nhóm của các em là đội kỹ thuật của một tổ chức (giả định). Tổ chức này cần một "records-and-decision engine": phần mềm lưu một tập bản ghi ngày càng lớn, và trả lời thật nhanh một số câu hỏi vận hành cố định về tập đó, kể cả khi dữ liệu thay đổi liên tục.

Khách hàng không biết hash table hay binary search tree là gì, và cũng không cần biết. Họ chỉ mô tả hệ thống phải làm gì.

Yêu cầu của đồ án có hai phần:

2 yêu cầu giống nhau cho mọi nhóm (Mục 5.1), để các nhóm có một nền tảng chung so sánh được với nhau.
Phần còn lại, các em tự tìm ra bằng cách phân tích lĩnh vực (domain) nhóm chọn (Mục 5.2). Vì thế, hai nhóm cùng chọn một lĩnh vực vẫn có thể ra những yêu cầu khác nhau nếu đọc đề theo cách khác nhau.
⚠️ Đừng nêu tên cấu trúc dữ liệu trước khi hoàn thành phân tích ở Mục 5 và Mục 6. Làm vậy bị coi là đi tắt (shortcut), không phải giải pháp (xem Mục 18).

2.2 Danh sách lĩnh vực (domain menu)
Mỗi nhóm chọn một lĩnh vực dưới đây, hoặc tự đề xuất lĩnh vực riêng (Mục 2.3).

Lĩnh vực	Mô tả ngắn
Thư viện / mượn tài liệu	Thành viên mượn và trả tài liệu. Nhân viên cần tra cứu nhanh, duyệt theo phạm vi, cơ chế đặt trước / xếp hàng chờ (hold/waitlist), và khái niệm "gần đây" hoặc "đang được quan tâm".
Đăng ký học phần & waitlist	Sinh viên tìm và đăng ký lớp. Phòng đào tạo cần tra cứu, duyệt theo mã ngành/khoa, quản lý danh sách chờ và lịch sử thêm/hủy môn.
Hàng đợi & hồ sơ bệnh nhân phòng khám	Phòng khám theo dõi bệnh nhân và lượt khám. Nhân viên cần tra cứu, duyệt lịch hẹn theo khoảng thời gian, ưu tiên theo mức độ khẩn cấp (triage), và xem danh sách "vừa được khám".
Kho hàng & xử lý đơn hàng thương mại điện tử	Cửa hàng online quản lý danh mục sản phẩm và đơn hàng. Nhân viên cần tra cứu, duyệt sản phẩm, ưu tiên xử lý đơn gấp, và xem danh sách "vừa xem / vừa nhập kho".
Đặt vé sự kiện / địa điểm	Nền tảng bán vé quản lý các lượt đặt chỗ. Nhân viên cần tra cứu, duyệt theo khoảng (suất chiếu / ghế), quản lý danh sách chờ (standby) và lịch sử giao dịch gần đây.
Ticket hỗ trợ khách hàng	Bộ phận hỗ trợ quản lý ticket. Nhân viên cần tra cứu, duyệt theo ngày / mức SLA, leo thang ưu tiên (escalation), và xem danh sách "ticket vừa xử lý" khi chuyển qua lại giữa các ticket.

2.3 Đề xuất lĩnh vực riêng
Nhóm có thể đề xuất một lĩnh vực khác. Giảng viên phải duyệt đề xuất trước khi nhóm bước vào giai đoạn Design. Khi đề xuất, hãy kiểm tra trước rằng lĩnh vực của nhóm không kéo theo các nội dung ngoài phạm vi (Mục 6.4).

↑ Về mục lục

3. Chuẩn đầu ra liên quan (CLO alignment)
   Đồ án là minh chứng chính (primary) cho các CLO sau:

CLO	Nội dung (tóm tắt)
CLO1	Mô hình hóa bài toán qua input/output/ràng buộc; lập luận đúng đắn (correctness); xác định phản ví dụ (counterexample).
CLO3	Cài đặt, kiểm thử, debug các cấu trúc dữ liệu cốt lõi; kết nối cài đặt với chi phí đã phân tích; chịu trách nhiệm cá nhân về tính đúng đắn.
CLO7	Cài đặt và phân tích các cấu trúc dữ liệu phân cấp (hierarchical); đánh giá điều kiện suy giảm hiệu năng (degradation).
CLO8 (capstone)	Đánh giá một bài toán mới; xác định access pattern và dominant operation; chọn và bảo vệ cấu trúc dữ liệu đã chọn, cả ở mức cá nhân lẫn nhóm.
Đồ án củng cố (reinforce) thêm hai CLO dưới đây, nhưng không phải minh chứng chính:

CLO	Vì sao chỉ củng cố
CLO4 (tìm kiếm & sắp xếp cơ bản)	Chỉ xuất hiện khi lĩnh vực của nhóm thực sự cần nạp dữ liệu số lượng lớn (bulk load) và sắp xếp; không ép mọi nhóm phải có. Minh chứng chính cho CLO4 nằm ở Continuous Assessment.
CLO6 (divide-and-conquer)	Tương tự: chỉ xuất hiện ở chỗ thiết kế của nhóm thực sự cần đến.
CLO2 (ký hiệu tiệm cận) và CLO5 (đệ quy, recurrence) không được đánh giá qua đồ án. Hai CLO này đã có minh chứng chính từ bài kiểm tra.

↑ Về mục lục

4. Nhiệm vụ bắt buộc
   Toàn bộ việc nhóm phải làm, theo đúng thứ tự:

Chọn hoặc đề xuất một lĩnh vực (Mục 2).
Mỗi thành viên tự viết bài đọc-hiểu đề bài của riêng mình, trước khi cả nhóm thảo luận chung (D1).
Phân tích lĩnh vực để đáp ứng 2 yêu cầu bắt buộc chung (Mục 5.1), và tự lựa chọn 2–3 yêu cầu riêng của lĩnh vực (Mục 5.2). Không được sao chép yêu cầu từ nhóm khác, kể cả khi hai lĩnh vực giống nhau.
Xác định ít nhất một xung đột yêu cầu thực sự và giải quyết nó (Mục 5.4): kết hợp 2 cấu trúc, hoặc chấp nhận một đánh đổi (trade-off) có chủ đích trên một cấu trúc duy nhất.
Lập bảng so sánh và áp dụng quy trình Q1–Q4 (Mục 6.1) cho mọi yêu cầu, cả bắt buộc lẫn tự lựa chọn.
Thiết kế kiến trúc 3 tầng: presentation, DSA core, persistence (Mục 7).
Cài đặt giải pháp, trong đó có ít nhất 2 cấu trúc dữ liệu tự cài đặt từ đầu (from scratch), thực sự trung tâm trong các quyết định thiết kế (Mục 6.2).
Cung cấp bằng chứng hiệu năng phù hợp với quy mô của lĩnh vực (Mục 5.3).
Kiểm thử, debug và viết tài liệu cho hệ thống.
Quyết định đầu tư bao nhiêu cho web visualization (Mục 8). Nếu làm rất ít hoặc không làm, giải thích ngắn gọn vì sao.
Trình bày và bảo vệ cá nhân kết quả (Mục 14).
↑ Về mục lục

5. Yêu cầu chức năng và kỹ thuật

5.1 Hai yêu cầu bắt buộc chung (giống nhau cho mọi nhóm)
Mã	Hệ thống phải làm được	Vì sao bắt buộc với mọi nhóm
MC1 — Tra cứu chính xác ở quy mô lớn	Lấy ra đúng một bản ghi theo một trường dữ liệu quan trọng của nó, một cách tin cậy, ở quy mô dữ liệu mà quét tuyến tính (linear scan) sẽ bị chậm.	Hệ thống quản lý dữ liệu nào cũng cần. Yêu cầu này không ép sẵn một cấu trúc cụ thể: hash table hay một chỉ mục dạng cây đều có thể là câu trả lời đúng, tùy vào các yêu cầu còn lại.
MC2 — Truy xuất theo thứ tự / khoảng / mức ưu tiên	Lĩnh vực phải có ít nhất một thao tác thường xuyên cần đến thứ tự: trả kết quả đã sắp xếp, lấy một khoảng giá trị (range), hoặc lặp đi lặp lại việc lấy phần tử cực trị (ưu tiên cao nhất / sớm nhất).	Đây là loại câu hỏi hash table không thể trả lời. Tham khảo chương 16 trong giáo trình để có lựa chọn tốt.

5.2 Yêu cầu do nhóm tự lựa chọn (2–3 yêu cầu)
Trong giai đoạn hình thành ý tưởng, mỗi nhóm tự xác định 2–3 thao tác bổ sung riêng của lĩnh vực mình. Các thao tác này phải đến từ phân tích của chính nhóm, không lấy từ một danh sách có sẵn.

Một yêu cầu tự lựa chọn chỉ hợp lệ khi thỏa cả ba điều kiện:

là thao tác mà người dùng hệ thống thực sự cần;
được diễn đạt mà không nêu tên cấu trúc dữ liệu;
đủ khác biệt, không phải MC1/MC2 được viết lại theo cách khác.
Một vài ví dụ về dạng yêu cầu phù hợp (để tham khảo, không phải danh sách để chọn):

hoàn tác (undo) hành động gần nhất;
xử lý theo nguyên tắc đến trước, phục vụ trước;
tìm kiếm theo tiền tố (prefix / autocomplete);
một danh sách "vừa được thao tác" luôn phải cập nhật;
một bộ nhớ đệm (cache) có giới hạn dung lượng;
một báo cáo tạo một lần, sau đó chỉ đọc nhiều lần.
Vì mỗi nhóm tự khám phá yêu cầu của mình, hai nhóm cùng lĩnh vực hoàn toàn có thể có yêu cầu khác nhau, và do đó chọn cấu trúc dữ liệu khác nhau.

5.3 Bằng chứng hiệu năng (điều chỉnh theo quy mô lĩnh vực)
Nhóm phải chứng minh bằng thực nghiệm rằng giải pháp cho MC1/MC2 chạy đúng như phân tích độ phức tạp (theo như lý thuyết hay phân tích của nhóm), ở quy mô đủ lớn để thấy rõ khác biệt so với cách làm tuyến tính (phương pháp naive).

Quy mô dữ liệu thực tế của mỗi lĩnh vực rất khác nhau: một hệ thống ticket hỗ trợ và danh mục học phần của một trường không cùng bậc độ lớn. Vì vậy, nhóm tự đề xuất một mục tiêu quy mô hợp lý. Nếu chưa có cơ sở nào tốt hơn, dùng mức tối thiểu sau:

ít nhất 10.000 bản ghi giả lập;
đo ở ít nhất 2 mốc quy mô cách nhau ít nhất một bậc độ lớn (order of magnitude), ví dụ 10.000 và 100.000.
💡 Nơi hợp lý nhất để lấy số liệu này là bước nạp dữ liệu ban đầu (bulk load) của tầng persistence (Mục 7.3).

5.4 Yêu cầu xung đột (bắt buộc; cách giải quyết do nhóm chọn)
Trong thiết kế của nhóm phải có ít nhất một cặp yêu cầu thực sự xung đột nhau, nghĩa là không có cấu trúc dữ liệu nào đã học đáp ứng tốt cả hai. Cặp đó có thể là hai yêu cầu tự lựa chọn, hoặc một yêu cầu tự lựa chọn với một yêu cầu bắt buộc chung.

Nhóm trình bày cách giải quyết theo một trong hai hướng:

Kết hợp cấu trúc (composition): dùng 2 cấu trúc, mỗi cấu trúc lo phần mà cấu trúc kia không làm được, và giữ chúng luôn đồng bộ. Đây là mô hình Chương 16 dùng cho LRU cache.
Đánh đổi có chủ đích trên một cấu trúc (trade-off): chọn một cấu trúc duy nhất, nói rõ thao tác nào bị hy sinh và vì sao sự hy sinh đó chấp nhận được trong lĩnh vực này.
Chương 16 nói rõ: kết hợp cấu trúc chỉ là một trong các cách hợp lý, không phải cách duy nhất. Phần được chấm là lập luận của nhóm, không phải cơ chế cụ thể được chọn. (Và đừng chép nguyên ví dụ LRU cache của Chương 16 — xem Mục 18.)

↑ Về mục lục

6. Kiến thức DSA bắt buộc sử dụng

6.1 Khung lựa chọn của Chương 16 (phương pháp bắt buộc)
Với mọi yêu cầu ở Mục 5, cả bắt buộc lẫn tự lựa chọn, nhóm phải áp dụng và trình bày rõ hai công cụ sau.

Bảng so sánh theo 7 tiêu chí:

find-by-key
find-by-position
chi phí insert/delete
ordered traversal
range/neighbour query
extremes
worst-case vs. average-case
Quy trình quyết định Q1–Q4:

Q1 — Có cần thứ tự không?
Q2 — Loại key là gì, workload ra sao?
Q3 — Có chấp nhận được worst-case không?
Q4 — Các yếu tố phi tiệm cận là gì?
Mỗi quyết định chọn cấu trúc phải nêu rõ hai điều:

đánh đổi (trade-off) nhóm đã chấp nhận;
điều kiện khiến lựa chọn đó không còn đúng nữa.

6.2 Các cấu trúc trong phạm vi và yêu cầu tự cài đặt
Các cấu trúc được phép dùng:

dynamic array, sorted array;
singly / doubly linked list;
stack, queue, deque;
hash table;
balanced BST (chỉ cần hiểu khái niệm tự cân bằng; không bắt buộc tự cài đặt logic xoay AVL hay red-black);
binary heap / priority queue;
trie và Union-Find (chỉ khi một yêu cầu tự lựa chọn thực sự cần tìm kiếm theo tiền tố, hoặc cần trả lời câu hỏi "có cùng nhóm hay không").
Ít nhất 2 cấu trúc dữ liệu quan trọng, thực sự trọng tâm trong quyết định thiết kế của nhóm, phải được tự cài đặt từ đầu. Đó phải là những cấu trúc nhóm đã chọn qua lập luận Q1–Q4 ở Mục 6.1, chứ không phải hai cấu trúc dễ, trùng chức năng nhau, chỉ để "cho đủ số lượng".

6.3 Giải thuật nạp dữ liệu — thường cần, nhưng không ép buộc
Để chuẩn bị dữ liệu nạp hàng loạt (Mục 5.3, Mục 7.3) cho MC1/MC2, cách tự nhiên nhất là dùng một giải thuật divide-and-conquer (merge sort hoặc quicksort). Sau đó, binary search (hoặc một cơ chế tra cứu tương đương) là cách tự nhiên để truy vấn dữ liệu đó.

Nếu lĩnh vực và các yêu cầu của nhóm thực sự không cần sắp xếp hàng loạt hay chia-để-trị ở đâu cả, nhóm không phải cố "gán" thêm một chỗ để dùng. Khi đó báo cáo phải nói rõ điều này và giải thích vì sao. Nhận ra khi nào một kỹ thuật không áp dụng được cũng là một phần của CLO8, quan trọng không kém việc áp dụng nó.

6.4 Ngoài phạm vi
Các nội dung sau không nằm trong phạm vi đồ án:

biểu diễn và duyệt đồ thị (graph, BFS/DFS);
thuật toán đường đi ngắn nhất, cây khung nhỏ nhất;
thiết kế greedy, dynamic programming, backtracking;
lập luận P/NP / intractability.
Nếu lĩnh vực của nhóm có xu hướng cần đến các nội dung này (ví dụ "định tuyến tối ưu", "đường đi ngắn nhất"), nhóm phải điều chỉnh lại đề bài.

↑ Về mục lục

7. Kiến trúc hệ thống: Presentation / DSA Core / Persistence
   Hệ thống phải chia thành 3 tầng rõ ràng. Báo cáo Design (D3) phải có một đoạn ngắn hoặc một sơ đồ đơn giản cho biết logic của từng yêu cầu nằm ở tầng nào.

Tầng	Được làm	Không được làm
Presentation	Nhận input, hiển thị output	Chứa logic cấu trúc dữ liệu
DSA Core	Chứa các cấu trúc đã chọn; thực thi mọi thao tác ở Mục 5	—
Persistence	Nạp dữ liệu khi khởi động, ghi ra khi lưu/tắt	Trả lời truy vấn thay cho DSA Core

7.1 Tầng Presentation (giao diện). Có thể là command-line, script demo, giao diện web tối giản (Mục 8), hoặc kết hợp. Tầng này chỉ nhận input và hiển thị output, không được chứa logic cấu trúc dữ liệu.

7.2 Tầng DSA Core / logic ứng dụng (tầng được đánh giá chính). Đây là nơi chứa các cấu trúc dữ liệu đã chọn và biện minh ở Mục 6, và là nơi mọi thao tác ở Mục 5 (MC1, MC2, các yêu cầu tự lựa chọn) thực sự được thực thi.

7.3 Tầng Persistence (lưu trữ bền vững).

Tối thiểu: file CSV hoặc JSON. Nạp vào cấu trúc trong bộ nhớ khi khởi động, ghi ra khi lưu hoặc tắt chương trình.
Nâng cao (tùy chọn): SQLite hoặc một cơ sở dữ liệu nhẹ khác.
⚠️ Tầng persistence chỉ để lưu trữ, không để truy vấn. MC1, MC2 và mọi yêu cầu tự lựa chọn phải chạy trên cấu trúc dữ liệu trong bộ nhớ của nhóm, không thông qua WHERE, ORDER BY, hay index có sẵn của SQLite. Nạp bảng rồi dùng SQL để trả lời trực tiếp những yêu cầu mà đồ án đang đánh giá bị coi là lỗi thiết kế (tiêu chí Kiến trúc, Mục 15 — thành phần C), không được tính là cách làm sáng tạo.

Không yêu cầu và không kỳ vọng: chuẩn hóa (normalization), quản lý transaction, kiến trúc ORM, cơ sở dữ liệu phân tán, hay bất kỳ chiến lược indexing riêng của database nào. Nếu dùng SQLite, chỉ cần một bảng phẳng (flat table) phản ánh cấu trúc bản ghi trong bộ nhớ.

↑ Về mục lục

8. Web-based visualization
   Mức yêu cầu: khuyến khích mạnh, nhưng không bắt buộc.

Phát triển web không phải là một CLO của học phần này.
Visualization có giá trị thật (dù chỉ là thứ yếu) trong việc hỗ trợ CLO8. Một hình minh họa heap hay một biểu đồ benchmark có thể giúp câu trả lời trong buổi bảo vệ rõ và nhanh hơn.
Một giao diện đơn giản là hoàn toàn đủ: in cây ra console, một trang HTML cơ bản hiển thị trạng thái cấu trúc, hoặc một biểu đồ benchmark.
Nhóm không làm visualization chỉ cần nêu lý do ngắn gọn trong báo cáo Design và không bị trừ điểm, miễn là phần demo (Mục 14) vẫn thể hiện rõ các hành vi bắt buộc bằng cách khác: console output có chú thích, trace table, hoặc video ngắn.
Visualization chỉ ảnh hưởng đến tiêu chí Giao tiếp (Mục 15 — thành phần E) khi nó thực sự giúp giải thích rõ hơn. Một giao diện đẹp mà lập luận yếu thì vẫn không được cộng điểm.
↑ Về mục lục

9. Sản phẩm bàn giao (Deliverables)
   Cột "Hạn nộp" ghi theo giai đoạn; ngày cụ thể của từng giai đoạn xem ở Mục 13.

# Sản phẩm	Cấp độ	Hạn nộp

D1	Bài đọc-hiểu đề bài cá nhân (tối đa 1 trang)	Cá nhân	Conceive
D2	Tài liệu Yêu cầu & Bài toán: lĩnh vực, xác nhận MC1/MC2, 2–3 yêu cầu tự lựa chọn kèm lý do lựa chọn	Nhóm	Conceive
D3	Báo cáo Thiết kế & Biện minh lựa chọn: bảng so sánh, quy trình Q1–Q4, giải pháp cho yêu cầu xung đột (Mục 5.4), phương án bị loại, sơ đồ kiến trúc (Mục 7)	Nhóm, phần biện minh của từng cá nhân được ghi rõ	Design
D4	Mã nguồn (3 tầng, ≥2 cấu trúc tự cài đặt, có test), lịch sử commit gắn với từng thành viên	Nhóm, truy vết được từng cá nhân	Implement
D5	Bộ test tự động + nhật ký debug + bằng chứng hiệu năng (Mục 5.3)	Nhóm, có phần do từng cá nhân viết	Implement
D6	Peer technical review: mỗi thành viên review một thành phần của một bạn cùng nhóm (tối đa nửa trang)	Cá nhân	Implement
D7	Nhật ký sử dụng AI & bài phản tư (reflection) cá nhân	Cá nhân	Operate
D8	Demo nhóm + bảo vệ cá nhân (Mục 14)	Cá nhân + Nhóm	Defense
D9	Gói nộp bài cuối cùng (tổng hợp toàn bộ)	Nhóm	Defense
↑ Về mục lục

10. Vai trò nhóm và hợp tác
    Phân vai trò trong nhóm 4–5 người là để tổ chức công việc cho trôi chảy, không để cho bạn nào được bỏ qua phần kỹ thuật.

Mỗi thành viên phải sở hữu ít nhất:

một đóng góp kỹ thuật thực chất — một thành phần do mình cài đặt; và
một đóng góp về lập luận/thiết kế — một yêu cầu do mình phân tích và biện minh theo Mục 6.1.
Thành viên chỉ làm tài liệu hoặc chỉ thuyết trình cuối kỳ thì không đạt yêu cầu này.

Dù giữ vai trò nào, mỗi thành viên phải giải thích được thiết kế tổng thể của hệ thống trong buổi bảo vệ (Mục 14), không chỉ phần của riêng mình.

Biên bản ngắn gọn của các buổi họp nhóm định kỳ, cùng với lịch sử version control, là bằng chứng đóng góp.

↑ Về mục lục

11. Cơ chế đánh giá cá nhân (Individual accountability)
    Một sản phẩm nhóm chạy tốt không tự nó chứng minh được rằng từng thành viên đã đạt các CLO ở Mục 3. Vì vậy đồ án dùng các cơ chế sau để tạo bằng chứng gắn với từng người:

Cơ chế	Chứng minh điều gì
Bài đọc-hiểu cá nhân (D1)	Khả năng tự mô hình hóa bài toán, trước khi thảo luận nhóm
Phần biện minh thiết kế do cá nhân viết (D3)	Tự áp dụng được khung Chương 16
Quyền sở hữu thành phần (component ownership)	Trách nhiệm cài đặt của cá nhân — dựa trên version control và tuyên bố sở hữu yêu cầu trong D3, không chỉ dựa vào số lượng commit
Peer technical review (D6)	Kỹ năng giao tiếp, lập luận dựa trên bằng chứng, cởi mở với phản hồi
Bài phản tư cá nhân (một phần của D7)	Sự kiên trì (persistence) và tinh thần trách nhiệm
Nhật ký sử dụng AI (một phần của D7)	Sử dụng AI có trách nhiệm, liêm chính học thuật
Đánh giá đóng góp chéo (peer rating), bảo mật	Điều chỉnh để chống "ăn theo" — chỉ điều chỉnh, không thay thế các minh chứng khác
Bảo vệ cá nhân, có 1 câu hỏi về thành phần của bạn cùng nhóm (Mục 14)	Bảo vệ được phần việc của mình và hiểu toàn bộ hệ thống
Nếu trong buổi bảo vệ, một thành viên không giải thích, trace hay chỉnh sửa được đoạn code ghi tên mình, phần điểm cá nhân tương ứng sẽ bị ảnh hưởng trực tiếp.

↑ Về mục lục

12. Quy định sử dụng AI
    AI được dùng thoải mái ở tầng giao diện. Ở tầng DSA core, các em vẫn được dùng nhưng phải tự giải trình được mọi thứ.

Tầng	Mức cho phép	Các em cần làm gì
Presentation / Web	Dùng rộng rãi	Ghi chú ngắn trong nhật ký AI
DSA core / logic ứng dụng	Được dùng, có trách nhiệm giải trình	Hiểu, kiểm chứng, kiểm thử, chỉnh sửa và giải thích được; nhóm có ít nhất một AI-audit

12.1 Tầng Presentation / Web — cho phép dùng rộng rãi
Các em có thể dùng AI nhiều cho HTML/CSS, framework frontend, UI component, biểu đồ, hiệu ứng, code visualization, boilerplate, và phần tích hợp API giữa tầng presentation với tầng DSA core. Tầng này không dùng để đánh giá năng lực DSA, nên chỉ cần ghi chú ngắn trong nhật ký sử dụng AI.

12.2 Tầng DSA core / logic ứng dụng — có trách nhiệm giải trình
Các em có thể dùng AI để khám phá ý tưởng, viết bản nháp đầu tiên, hoặc kiểm tra lại lập luận. Nhưng với mọi thứ thuộc tầng core, các em phải hiểu, kiểm chứng, kiểm thử, chỉnh sửa được và giải thích được trong buổi bảo vệ.

Mỗi nhóm phải có ít nhất một AI-audit được ghi lại, gồm:

một gợi ý thiết kế hoặc một đoạn code do AI tạo ra mà nhóm đã kiểm tra;
lỗi hoặc giả định ẩn mà nhóm phát hiện ra (hoặc xác nhận là không có, kèm lý do);
những gì nhóm đã thay đổi sau khi kiểm tra.

12.3 Công bố và buổi bảo vệ
Mỗi sinh viên tự duy trì nhật ký sử dụng AI cá nhân (một phần của D7), ghi rõ: công cụ đã dùng, mục đích, phần công việc chịu ảnh hưởng, và cách đã kiểm chứng.

Buổi bảo vệ cá nhân diễn ra không có AI, không dùng tài liệu nào ngoài những gì nhóm đã nộp, và không có bạn cùng nhóm hỗ trợ trong lượt trả lời của mình.

↑ Về mục lục

13. Mốc thời gian / quy trình làm việc
    Ngày (theo lịch học)	Giai đoạn	Việc cần đạt
    Ngày 3	Bắt đầu Conceive	Thành lập nhóm; chọn hoặc đề xuất lĩnh vực và được duyệt (Mục 2).
    Ngày 5	Kết thúc Conceive	Nộp D1 và D2, gồm 2–3 yêu cầu tự lựa chọn kèm lý do.
    Ngày 5 → Ngày 12	Design (liên tục)	Đưa ra lựa chọn cấu trúc ban đầu, có lập luận, theo tiến độ học từng chương liên quan.
    Ngày 7	Implement (giai đoạn đầu)	MC1/MC2 chạy được; đã có khung tầng persistence.
    Ngày 12	Implement (giai đoạn cuối) + xác nhận quy mô	Cài đặt cơ bản hoàn tất, kể cả giải pháp cho yêu cầu xung đột (Mục 5.4); xác nhận với giảng viên mục tiêu quy mô cho bằng chứng hiệu năng (Mục 5.3).
    Ngày 13	Design (chính thức)	Nộp bản nháp Báo cáo Thiết kế & Biện minh lựa chọn (D3), áp dụng đầy đủ khung Chương 16 (lúc này đã học xong).
    Ngày 14–15	Operate / Evaluate / Defense	Demo nhóm, trình bày bằng chứng hiệu năng, bảo vệ cá nhân, nộp bài cuối cùng (D9).
    ↑ Về mục lục
14. Trình bày và bảo vệ (vấn đáp)
    Mỗi nhóm có ba phần, diễn ra vào Ngày 14–15:
15. Demo nhóm (khoảng 3 phút). Cho thấy hệ thống đáp ứng MC1, MC2 và các yêu cầu tự lựa chọn, kèm bằng chứng hiệu năng.
16. Bảo vệ cá nhân (khoảng 2,5 phút mỗi thành viên). Từng người trả lời, không có gợi ý từ bạn cùng nhóm:

giải thích, trace hoặc chỉnh sửa một đoạn code ghi tên mình;
bảo vệ một quyết định thiết kế (đánh đổi + điều kiện khiến nó không còn đúng);
trả lời một câu hỏi giả định: "nếu yêu cầu này thay đổi thì sao?";
trả lời một câu hỏi về thành phần của một bạn cùng nhóm;
trả lời một câu hỏi lấy từ nhật ký sử dụng AI của chính mình.
3. Câu hỏi cho cả nhóm (khoảng 2 phút). Về phương án bị loại, cách giải quyết yêu cầu xung đột, hoặc một tình huống giả định.

Buổi bảo vệ diễn ra không có AI, không có ghi chú ngoài tài liệu nhóm đã nộp, và không có bạn cùng nhóm hỗ trợ trong lượt trả lời của từng người.

↑ Về mục lục

15. Tiêu chí đánh giá và rubric
    Trọng số các thành phần, tính trong 50% điểm của đồ án:

Thành phần	Trọng số	Cấp độ
A. Conceive & Phân tích lĩnh vực (D1, D2)	15%	Cá nhân + Nhóm
B. Thiết kế & Biện minh lựa chọn (D3)	20%	Nhóm, có phần cá nhân
C. Cài đặt, Kiến trúc & Kiểm thử (D4, D5)	30%	Cá nhân + Nhóm
D. Bảo vệ cá nhân (D8, lượt cá nhân)	25%	Cá nhân
E. Demo nhóm & Giao tiếp (D8, lượt nhóm)	10%	Nhóm

15.1 Mức đánh giá
Có 4 mức: Xuất sắc (4) / Tốt (3) / Cần cải thiện (2) / Chưa đạt (1).

A. Conceive & Phân tích lĩnh vực (15%)

Tiêu chí	Xuất sắc	Tốt	Cần cải thiện	Chưa đạt
Mô hình hóa bài toán (D1+D2)	Input/output/ràng buộc chính xác; edge case được tìm ra trước khi bàn đến bất kỳ cấu trúc nào	Khá chính xác; thiếu vài chi tiết nhỏ	Diễn đạt theo hướng "cấu trúc trước"; thiếu nhiều yêu cầu	Sao chép mô tả lĩnh vực, không có phân tích riêng
lựa chọn yêu cầu riêng của lĩnh vực	2–3 thao tác thực sự, khác biệt rõ, có lý do lựa chọn thuyết phục	Có yêu cầu nhưng lý do còn mỏng	Yêu cầu gần như lặp lại MC1/MC2	Không có yêu cầu tự lựa chọn thực sự

B. Thiết kế & Biện minh lựa chọn (20%)

Tiêu chí	Xuất sắc	Tốt	Cần cải thiện	Chưa đạt
Bảng so sánh & quy trình Q1–Q4	Đúng, đầy đủ, cụ thể theo lĩnh vực cho mọi yêu cầu	Đúng cho hầu hết; sai sót nhỏ	Chung chung hoặc chưa đầy đủ	Chỉ có khẳng định, không có lập luận
Giải quyết yêu cầu xung đột (Mục 5.4)	Xung đột thật sự, giải quyết hợp lý (kết hợp hoặc đánh đổi), lập luận rõ ràng	Giải quyết đúng; lập luận còn mỏng	Xung đột gượng ép hoặc giải quyết hời hợt	Không có xung đột thực sự
Phương án bị loại	Lý do cụ thể, chính xác	Lý do đúng một phần	Lý do hời hợt ("vì nó chậm hơn")	Không đề cập

C. Cài đặt, Kiến trúc & Kiểm thử (30%)

Tiêu chí	Xuất sắc	Tốt	Cần cải thiện	Chưa đạt
Tính đúng đắn của MC1/MC2 + yêu cầu tự lựa chọn	Mọi thao tác đúng, kể cả edge case	Đúng với trường hợp thông thường; vài lỗi edge case	Thao tác cơ bản hoạt động, nhiều edge case lỗi	Không đáp ứng được yêu cầu do chính nhóm đề ra
Cấu trúc tự cài đặt (Mục 6.2)	≥2 cấu trúc, trung tâm cho quyết định thật, được test tốt, gắn với chi phí đã phân tích	≥2 cấu trúc, có test; liên kết chi phí còn mỏng	Chỉ 1, hoặc cấu trúc tầm thường/trùng lặp để đối phó	Không có
Kiểm thử & debug	Test tự động phủ mọi yêu cầu; nhật ký debug cho thấy quá trình lặp thật sự	Phủ hầu hết; nhật ký còn sơ sài	Test thủ công, ít bằng chứng debug	Không có bộ test có ý nghĩa
Kiến trúc & tách tầng persistence (Mục 7)	Tách 3 tầng rõ ràng; persistence chỉ load/save	Khá rõ ràng; một lỗi nhỏ để lộ logic sang persistence	Persistence thực hiện một phần thao tác chính (vd. ORDER BY thay cho MC2)	Persistence gần như thay thế hoàn toàn tầng DSA core
Bằng chứng hiệu năng (Mục 5.3)	Minh chứng thực nghiệm rõ ràng, ở quy mô đã xác nhận, diễn giải đúng	Có, diễn giải đúng một phần	Có nhưng không gắn với lập luận độ phức tạp	Không có, hoặc số liệu không đáng tin

D. Bảo vệ cá nhân (25%)

Tiêu chí	Xuất sắc	Tốt	Cần cải thiện	Chưa đạt
Giải thích/trace code của chính mình	Trôi chảy, không cần gợi ý, chính xác	Đúng, cần gợi ý nhỏ	Khó giải thích nếu không được gợi ý nhiều	Không thể giải thích được code của mình
Bảo vệ quyết định thiết kế	Nêu chính xác đánh đổi + điều kiện thay đổi; xử lý đúng câu hỏi giả định	Đúng; thiếu sót nhỏ	Lập luận chung chung; trả lời sai câu hỏi giả định	Không bảo vệ được quyết định
Hiểu toàn bộ hệ thống / thành phần bạn cùng nhóm	Giải thích đúng về mặt khái niệm	Có sai sót nhỏ	Chỉ hiểu sơ sài	Không hiểu gì ngoài phần của mình
Trách nhiệm giải trình về AI	Công bố chính xác; giải thích rõ đã kiểm chứng gì và vì sao	Có công bố; phần kiểm chứng còn mỏng	Công bố mơ hồ	Không công bố, hoặc trình bày sản phẩm AI như của mình

E. Demo nhóm & Giao tiếp (10%)

Tiêu chí	Xuất sắc	Tốt	Cần cải thiện	Chưa đạt
Sự rõ ràng & đầy đủ của demo	Mọi yêu cầu được minh họa rõ; bằng chứng hiệu năng trình bày và diễn giải đúng	Có minh họa; diễn giải còn mỏng	Demo một phần; yêu cầu chưa rõ	Không cho thấy hệ thống đáp ứng đúng yêu cầu đã đề ra
Giao tiếp (visualization chỉ được cộng ở đây, có giới hạn)	Giải thích rõ ràng, có hỗ trợ tốt — visualization (nếu có) chỉ được tính khi thực sự làm rõ hành vi DSA	Giải thích rõ; visualization (nếu có) chỉ là hỗ trợ nhỏ	Giải thích còn lộn xộn dù có hỗ trợ hình ảnh	Dựa vào hình thức đẹp thay cho lập luận thực chất
↑ Về mục lục

16. Bảng ánh xạ CLO — minh chứng đánh giá
    Các chữ A–E trong bảng là các thành phần rubric ở Mục 15.

CLO	Vai trò	Thành phần cung cấp minh chứng	Nhóm / Cá nhân
CLO1	Chính	A (mô hình hóa); C (đúng đắn / edge case); D (bảo vệ)	D1/D2 và bảo vệ: Cá nhân; kiểm thử: Nhóm
CLO3	Chính	C (cấu trúc tự cài đặt, test); D (giải thích code của mình)	Sở hữu thành phần + bảo vệ: Cá nhân; hệ thống: Nhóm
CLO4	Củng cố	C (bằng chứng hiệu năng, nếu bulk load của lĩnh vực cần sắp xếp)	Nhóm; giải thích cá nhân khi xuất hiện
CLO6	Củng cố	B/C (lựa chọn sort-and-search, nếu có)	Nhóm; giải thích cá nhân khi xuất hiện
CLO7	Chính	C (cài đặt cấu trúc phân cấp, xử lý suy giảm hiệu năng); D (bảo vệ về điều kiện suy giảm)	Cài đặt: Nhóm, có sở hữu cá nhân; bảo vệ: Cá nhân
CLO8	Chính (capstone)	B (Q1–Q4, giải quyết xung đột, phương án bị loại); D (bảo vệ quyết định thiết kế, hiểu toàn hệ thống); E (demo nhóm)	B: Nhóm, có phần cá nhân; D: Cá nhân; E: Nhóm
CLO2 và CLO5 không có trong bảng vì đồ án không phải nguồn minh chứng cho hai CLO này (Mục 3).

↑ Về mục lục

17. Minh chứng Kiến thức – Kỹ năng – Thái độ
    Kiến thức
    Gắn với các CLO "Chính" ở Mục 16. Thể hiện qua: phân tích yêu cầu (D2), bảng so sánh và quy trình Q1–Q4 (D3), cài đặt và kết nối với chi phí đã phân tích (D4/D5), và câu trả lời trong buổi bảo vệ (D8).

Kỹ năng
Kỹ năng kỹ thuật / lập trình

Cài đặt từ một đặc tả do chính nhóm xây dựng (D4).
Debug và kiểm thử có hệ thống (D5).
Gắn phân tích độ phức tạp với hành vi đo được trên thực tế (D5, Mục 5.3).
Tách kiến trúc thành presentation, logic, persistence (Mục 7); phát triển theo thành phần, có version control.
Kỹ năng chuyên môn / kỹ năng mềm

Làm việc nhóm và hợp tác (Mục 10).
Giao tiếp kỹ thuật: báo cáo D3, demo và bảo vệ D8.
Giải thích và bảo vệ quyết định kỹ thuật khi bị chất vấn (D8) — đây là cơ chế trung tâm cho CLO liên quan đến giao tiếp kỹ thuật.
Peer technical review (D6): đưa ra và tiếp nhận phản hồi cụ thể, thực chất về phần việc của bạn cùng nhóm.
Tự học: tìm hiểu cách một thư viện cài đặt cấu trúc dữ liệu, một phương pháp kiểm thử, hoặc (với nhóm làm visualization) một kỹ thuật chưa được dạy trực tiếp trên lớp.
Thái độ (chỉ dựa trên bằng chứng quan sát được)
Thái độ	Bằng chứng quan sát được trong đồ án
Chính xác (precision)	Thuật ngữ, ký hiệu đúng trong D3; code làm đúng những gì interface công bố.
Lập luận dựa trên bằng chứng (evidence-based reasoning)	Bảng so sánh có lập luận cụ thể theo lĩnh vực; bằng chứng hiệu năng (Mục 5.3) được trích dẫn để hỗ trợ lựa chọn.
Trách nhiệm với phần việc của mình	Tuyên bố sở hữu yêu cầu trong D3 cùng lịch sử version control; giải thích và chỉnh sửa được code của mình mà không cần gợi ý trong buổi bảo vệ.
Kiên trì giải quyết vấn đề	Nhật ký debug cho thấy một chỗ bế tắc thật và cách vượt qua; bài phản tư cá nhân (D7) nêu rõ một khó khăn cụ thể.
Cởi mở với giải pháp khác	Phần phương án bị loại trong D3, được bảo vệ cụ thể trong D8; peer review (D6) buộc các em tiếp cận cách làm khác của bạn cùng nhóm.
Liêm chính học thuật	Trích dẫn code bên ngoài và sản phẩm AI; quyền tác giả kiểm chứng được qua tuyên bố sở hữu yêu cầu; đề xuất lĩnh vực không sao chép nguyên văn.
Sử dụng AI có trách nhiệm	Nhật ký sử dụng AI (D7); AI-audit (Mục 12.2); giải thích những gì đã kiểm chứng hoặc thay đổi; bảo vệ không có AI.
↑ Về mục lục

18. Những lối tắt thường gặp — không được chấp nhận
    Nêu tên cấu trúc trước khi phân tích xong. Đây là cách nhanh nhất làm đồ án mất ý nghĩa. Bị trừ điểm ở thành phần B, dù code cuối cùng chạy tốt đến đâu.
    Yêu cầu tự lựa chọn chỉ là MC1/MC2 nói lại bằng lời khác. Phần khám phá phải thực sự mang lại điều mới (Mục 5.2).
    Để tầng persistence làm luôn việc của tầng DSA core, ví dụ dùng SELECT ... ORDER BY hay index của SQLite thay cho quyết định cấu trúc dữ liệu. Đây là lỗi kiến trúc (thành phần C, Mục 7.3), không phải mẹo hay.
    Hai cấu trúc "tự cài đặt" tầm thường hoặc trùng chức năng nhau, chỉ để cho đủ yêu cầu ở Mục 6.2, thay vì những cấu trúc mà phân tích của nhóm thực sự dẫn tới.
    Yêu cầu xung đột gượng ép hoặc giả tạo, chỉ để có cho đủ Mục 5.4.
    Số liệu benchmark giả hoặc chưa từng chạy thật cho Mục 5.3.
    Dùng web visualization che cho lập luận DSA yếu: trình bày một giao diện đẹp như thể đó là bằng chứng phân tích. Rubric thành phần E được thiết kế riêng để lựa chọn điều này.
    Đóng góp không đồng đều mà không có minh chứng cá nhân. Việc này được kiểm tra qua các cơ chế ở Mục 11, không chỉ qua lịch sử Git.
    Phần biện minh thiết kế do AI viết, trình bày mà không thực sự hiểu. Báo cáo đọc thì có vẻ đúng, nhưng tác giả không bảo vệ, kiểm chứng hay biến đổi được khi bị hỏi trong D8.
    Chép nguyên ví dụ LRU cache của Chương 16 làm giải pháp cho yêu cầu xung đột, không điều chỉnh theo lĩnh vực và lập luận riêng của nhóm.
    Chọn, hoặc dần trôi vào, một yêu cầu mang tính đồ thị ("đường đi ngắn nhất", "thứ tự giao hàng tối ưu"). Nội dung này nằm ngoài phạm vi Chương 1–16 (Mục 6.4) và sẽ bị lựa chọn khi duyệt đề xuất hoặc tại checkpoint Ngày 12.
    ↑ Về mục lục
19. Checklist nộp bài cho sinh viên
    Đến Ngày 5 (kết thúc Conceive):

 D1 — bài đọc-hiểu đề bài cá nhân, nộp trước buổi thảo luận thiết kế đầu tiên của nhóm
 D2 — tài liệu yêu cầu & bài toán: xác nhận lĩnh vực, đáp ứng MC1/MC2, 2–3 yêu cầu tự lựa chọn kèm lý do
Đến Ngày 12 (checkpoint cuối của Implement):

 Cài đặt chạy được cho MC1, MC2 và mọi yêu cầu tự lựa chọn
 Ít nhất 2 cấu trúc tự cài đặt, trung tâm cho quyết định thiết kế thật, có unit test (Mục 6.2)
 Đã có kiến trúc 3 tầng; persistence chỉ load/save (Mục 7)
 Đã cài đặt giải pháp cho yêu cầu xung đột (Mục 5.4)
 Đã xác nhận với giảng viên mục tiêu quy mô cho bằng chứng hiệu năng (Mục 5.3)
 Có bộ test tự động và nhật ký debug
 Đóng góp cá nhân của tôi thể hiện rõ trong version control
Đến Ngày 13 (Design — biện minh chính thức theo Chương 16):

 D3 — bảng so sánh và quy trình Q1–Q4 cho mọi yêu cầu, giải pháp cho yêu cầu xung đột, phương án bị loại, sơ đồ kiến trúc
 Phần biện minh do chính tôi viết trong D3
Đến Ngày 14–15 (Operate / Evaluate / Defense):

 Bằng chứng hiệu năng (Mục 5.3), kèm diễn giải bằng văn bản
 D6 — peer technical review của tôi cho một bạn cùng nhóm
 D7 — nhật ký sử dụng AI và bài phản tư cá nhân của tôi
 Đã nộp đánh giá đóng góp chéo (bảo mật)
 Tôi giải thích, trace và chỉnh sửa được bất kỳ đoạn code nào ghi tên mình, không cần xem tài liệu
 Tôi giải thích được, ở mức khái niệm, ít nhất một thành phần của một bạn cùng nhóm
 D9 — gói nộp bài cuối cùng đã hoàn chỉnh
