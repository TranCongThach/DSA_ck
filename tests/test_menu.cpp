// Kiểm thử tầng giao diện menu dòng lệnh qua istringstream / ostringstream.
#include <sstream>
#include <string>

#include "../src/core/engine.h"
#include "../src/storage/csv_storage.h"
#include "../src/ui/menu.h"
#include "check.h"

int main(int argc, char* argv[]) {
    std::string tempDir = (argc >= 2 && argv[1][0] != '\0') ? argv[1] : ".";

    // 1. Luồng chính: thêm sản phẩm, nhập kho, đặt đơn, xem đơn kế tiếp, xuất kho, gần đây, lưu và thoát.
    {
        Engine eng;
        std::istringstream in(
            "1\nP1\nSua tuoi\n"
            "2\nP1\n10\n"
            "4\nO1\n2099-12-31 23:59\n2\nP1 4\n\n"
            "6\n"
            "9\nO1\n"
            "11\n"
            "0\n");
        std::ostringstream out;
        runMenu(eng, tempDir, in, out);

        const Product* p1 = eng.findProduct("P1");
        CHECK(p1 != nullptr);
        if (p1) {
            CHECK(p1->onHand == 6);
            CHECK(p1->reserved == 0);
        }
        const Order* o1 = eng.findOrder("O1");
        CHECK(o1 != nullptr);
        if (o1) {
            CHECK(o1->state == OrderState::Completed);
            CHECK(o1->urgency == 2);
            CHECK(o1->deadline == 209912312359LL);
        }
        CHECK(eng.nextOrder() == nullptr);
        CHECK(eng.recentProducts().size() == 1);
        CHECK(out.str().find("O1") != std::string::npos);

        // Nạp lại từ file đã lưu ở lệnh 0
        SystemState loaded;
        std::string err;
        LoadResult lr = loadState(tempDir, loaded, err);
        CHECK(lr == LoadResult::Loaded);
        if (lr == LoadResult::Loaded) {
            Engine eng2;
            CHECK(eng2.importState(loaded, err));
            const Product* p1b = eng2.findProduct("P1");
            const Order* o1b = eng2.findOrder("O1");
            CHECK(p1b != nullptr && p1b->onHand == 6);
            CHECK(o1b != nullptr && o1b->state == OrderState::Completed);
        }
    }

    // 2. Đơn thiếu hàng -> WaitingStock, rồi nhập thêm và kiểm tra lại (lệnh 10)
    {
        Engine eng;
        std::istringstream in(
            "1\nP1\nBanh\n"
            "2\nP1\n2\n"
            "4\nO1\n2099-05-01 10:00\n1\nP1 5\n\n"
            "6\n"
            "10\nO1\n"
            "2\nP1\n3\n"
            "10\nO1\n");
        std::ostringstream out;
        runMenu(eng, tempDir, in, out);

        const Order* o1 = eng.findOrder("O1");
        CHECK(o1 != nullptr);
        if (o1) CHECK(o1->state == OrderState::Pending);
        const Product* p1 = eng.findProduct("P1");
        CHECK(p1 != nullptr && p1->onHand == 5 && p1->reserved == 5);
        CHECK(out.str().find("Kho vẫn chưa đủ hàng") != std::string::npos);
        CHECK(out.str().find("chờ hàng") != std::string::npos);
        CHECK(out.str().find("Không có đơn cần xử lý") != std::string::npos);
    }

    // 3. Số nhập sai (3abc, 1.5, rỗng, tràn số) và lệnh không có
    {
        Engine eng;
        std::istringstream in(
            "1\nP1\nTra\n"
            "2\nP1\n3abc\n"
            "2\nP1\n1.5\n"
            "2\nP1\n\n"
            "2\nP1\n99999999999999999999999\n"
            "99\n"
            "abc\n"
            "12\n2.5\n");
        std::ostringstream out;
        runMenu(eng, tempDir, in, out);

        const Product* p1 = eng.findProduct("P1");
        CHECK(p1 != nullptr && p1->onHand == 0);
        CHECK(eng.recentLimit() == DEFAULT_RECENT_LIMIT);
        CHECK(out.str().find("Giá trị không hợp lệ") != std::string::npos);
        CHECK(out.str().find("Lệnh không hợp lệ") != std::string::npos);
    }

    // 4. Hết input giữa chừng trong lệnh 4: thoát không lưu và không thêm đơn dở
    {
        Engine eng;
        std::istringstream in(
            "1\nP1\nNuoc\n"
            "4\nO_EOF\n2099-01-01 08:00\n1\nP1 2\n");
        std::ostringstream out;
        runMenu(eng, tempDir, in, out);

        CHECK(eng.productCount() == 1);
        CHECK(eng.orderCount() == 0);
        CHECK(eng.findOrder("O_EOF") == nullptr);
    }

    // 5. Mã sản phẩm có khoảng trắng vẫn đặt đơn được: số lượng là phần sau khoảng trắng cuối
    {
        Engine eng;
        std::istringstream in(
            "1\nSP 001\nBut bi\n"
            "2\nSP 001\n5\n"
            "4\nO1\n2099-01-01 08:00\n1\nSP 001   2\n\n"
            "4\nO2\n2099-01-01 08:00\n1\nSP\n");
        std::ostringstream out;
        runMenu(eng, tempDir, in, out);
        const Product* p = eng.findProduct("SP 001");
        CHECK(p != nullptr && p->reserved == 2);
        CHECK(eng.orderCount() == 1);
    }

    // 6. Lệnh 6 nêu lý do, lệnh 14 xem k đơn, lệnh 15 in heap; không đơn nào bị lấy ra
    {
        Engine eng;
        std::istringstream in(
            "1\nP1\nKeo\n"
            "2\nP1\n10\n"
            "4\nA1\n2099-01-02 08:00\n1\nP1 1\n\n"
            "4\nA2\n2099-01-01 08:00\n1\nP1 1\n\n"
            "4\nA3\n2099-01-03 08:00\n3\nP1 1\n\n"
            "6\n"
            "14\n5\n"
            "14\n0\n"
            "15\n");
        std::ostringstream out;
        runMenu(eng, tempDir, in, out);
        const std::string s = out.str();
        CHECK(eng.pendingCount() == 3);
        CHECK(s.find("Đứng trước A2 vì mức khẩn cấp cao hơn") != std::string::npos);
        const std::size_t p1 = s.find("1. Mã đơn: A3"), p2 = s.find("2. Mã đơn: A2"),
                          p3 = s.find("3. Mã đơn: A1");
        CHECK(p1 != std::string::npos && p2 != std::string::npos && p3 != std::string::npos);
        CHECK(p1 < p2 && p2 < p3);
        CHECK(s.find("Chỉ có 3 đơn") != std::string::npos);
        CHECK(s.find("Giá trị không hợp lệ") != std::string::npos);
        CHECK(s.find("Tầng 0:  [0] A3") != std::string::npos);
        CHECK(s.find("Tầng 1:") != std::string::npos);
    }

    // 7. Lệnh 15 với 20 đơn: in đủ 4 tầng, dòng "... còn" đúng số đơn còn lại, không đơn nào bị lấy ra
    {
        Engine eng;
        std::string input = "1\nP1\nKeo\n2\nP1\n100\n";
        for (int i = 1; i <= 20; ++i) {
            const std::string day = i < 10 ? "0" + std::to_string(i) : std::to_string(i);
            input += "4\nB" + day + "\n2099-03-" + day + " 08:00\n" + std::to_string(1 + i % 3) +
                     "\nP1 1\n\n";
        }
        input += "15\n";
        std::istringstream in(input);
        std::ostringstream out;
        runMenu(eng, tempDir, in, out);
        const std::string s = out.str();
        CHECK(eng.pendingCount() == 20);
        CHECK(s.find("Tầng 0:") != std::string::npos);
        CHECK(s.find("Tầng 1:") != std::string::npos);
        CHECK(s.find("Tầng 2:") != std::string::npos);
        CHECK(s.find("Tầng 3:") != std::string::npos);
        CHECK(s.find("Tầng 4:") == std::string::npos);
        CHECK(s.find("[14] ") != std::string::npos && s.find("[15] ") == std::string::npos);
        CHECK(s.find("... còn 5 đơn ở các tầng dưới.") != std::string::npos);
        const std::size_t tier3 = s.find("Tầng 3:");
        CHECK(tier3 != std::string::npos && s.find("[7] ", tier3) != std::string::npos);
    }

    // 8. Lệnh 6 nêu đủ ba lý do còn lại (2, 3, 4); lý do 1 đã có ở khối 6
    {
        // Lý do 2: cùng mức, hạn giao sớm hơn. Đặt khác mức rồi dùng lệnh 7 để đưa về cùng mức.
        Engine eng;
        std::istringstream in(
            "1\nP1\nKeo\n"
            "2\nP1\n10\n"
            "4\nC1\n2099-01-01 08:00\n1\nP1 1\n\n"
            "4\nC2\n2099-01-02 08:00\n3\nP1 1\n\n"
            "7\nC2\n1\n"
            "6\n");
        std::ostringstream out;
        runMenu(eng, tempDir, in, out);
        CHECK(out.str().find("Đã đổi mức khẩn cấp.") != std::string::npos);
        CHECK(out.str().find("Đứng trước C2 vì cùng mức, hạn giao sớm hơn.") != std::string::npos);
    }
    {
        // Lý do 3 và 4 cần giờ đặt do test quyết định (menu lấy giờ máy), nên đặt đơn thẳng vào Engine
        // rồi mới cho menu chạy lệnh 6.
        Engine eng;
        eng.addProduct("P1", "Keo");
        eng.restock("P1", 10, 209901010000LL);
        OrderLine l;
        l.productId = "P1";
        l.quantity = 1;
        const std::vector<OrderLine> one(1, l);
        const Time due = 209901021200LL;
        eng.placeOrder("D2", one, 209901010900LL, due, 2);   // đặt muộn hơn D1
        eng.placeOrder("D1", one, 209901010800LL, due, 2);
        std::istringstream in("6\n");
        std::ostringstream out;
        runMenu(eng, tempDir, in, out);
        CHECK(out.str().find("Đứng trước D2 vì cùng mức và hạn giao, đặt sớm hơn.") != std::string::npos);

        Engine eng2;
        eng2.addProduct("P1", "Keo");
        eng2.restock("P1", 10, 209901010000LL);
        eng2.placeOrder("F2", one, 209901010800LL, due, 2);  // trùng cả mức, hạn, giờ đặt
        eng2.placeOrder("F1", one, 209901010800LL, due, 2);
        std::istringstream in2("6\n");
        std::ostringstream out2;
        runMenu(eng2, tempDir, in2, out2);
        CHECK(out2.str().find("Đứng trước F2 vì trùng cả mức, hạn giao, giờ đặt; mã đơn nhỏ hơn.") !=
              std::string::npos);
        CHECK(out2.str().find("Mã đơn: F1") != std::string::npos);  // F1 được in là đơn kế tiếp
        CHECK(eng2.pendingCount() == 2);
    }

    return finish("menu");
}
