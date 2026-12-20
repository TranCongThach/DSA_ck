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

    // 6. R1 qua menu (lệnh 7): đổi mức khẩn cấp, kiểm tra đơn kế tiếp, lưu rồi nạp lại
    {
        Engine eng;
        std::istringstream in(
            "1\nP1\nSua\n"
            "2\nP1\n20\n"
            "4\nO1\n2099-01-01 10:00\n2\nP1 2\n\n"
            "4\nO2\n2099-01-01 12:00\n1\nP1 2\n\n"
            "7\nO2\n3\n"
            "6\n"
            "0\n");
        std::ostringstream out;
        runMenu(eng, tempDir, in, out);

        CHECK(eng.nextOrder() != nullptr && eng.nextOrder()->id == "O2");
        CHECK(eng.findOrder("O2")->urgency == 3);

        SystemState loaded;
        std::string err;
        CHECK(loadState(tempDir, loaded, err) == LoadResult::Loaded);
        Engine eng2;
        CHECK(eng2.importState(loaded, err));
        CHECK(eng2.nextOrder() != nullptr && eng2.nextOrder()->id == "O2");
        CHECK(eng2.findOrder("O2")->urgency == 3);
    }

    return finish("menu");
}
