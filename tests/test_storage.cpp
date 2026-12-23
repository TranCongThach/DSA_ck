#include "check.h"
#include "../src/storage/csv_storage.h"

#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

std::string joinPath(const std::string& dir, const std::string& name) {
    if (dir.empty()) {
        return name;
    }
    char last = dir[dir.size() - 1];
    if (last == '/' || last == '\\') {
        return dir + name;
    }
    return dir + "/" + name;
}

void writeRaw(const std::string& dir, const std::string& name, const std::string& data) {
    std::ofstream out(joinPath(dir, name).c_str(), std::ios::binary | std::ios::trunc);
    out.write(data.data(), static_cast<std::streamsize>(data.size()));
    out.close();
}

void removeAllFour(const std::string& dir) {
    const char* names[4] = {"products.csv", "orders.csv", "order_items.csv", "recent.csv"};
    for (int i = 0; i < 4; ++i) {
        std::remove(joinPath(dir, names[i]).c_str());
    }
}

void writeValidFour(const std::string& dir) {
    writeRaw(dir, "products.csv",
             "product_id,name,on_hand,reserved,last_change\n"
             "P1,Sua tuoi,100,10,202601011200\n");
    writeRaw(dir, "orders.csv",
             "order_id,placed_at,deadline,urgency,state\n"
             "O1,202601011000,202601021000,2,1\n");
    writeRaw(dir, "order_items.csv",
             "order_id,product_id,quantity\n"
             "O1,P1,10\n");
    writeRaw(dir, "recent.csv",
             "limit,5\n"
             "P1\n");
}

SystemState makeSampleState() {
    SystemState s;
    s.recentLimit = 7;
    s.recentProductIds.push_back("P2");
    s.recentProductIds.push_back("P1");

    Product p1;
    p1.id = "P1";
    p1.name = "Sữa tươi không đường";
    p1.onHand = 500;
    p1.reserved = 25;
    p1.lastChange = 202612172000LL;
    s.products.push_back(p1);

    Product p2;
    p2.id = "P2";
    p2.name = "Bánh mì đặc biệt";
    p2.onHand = 0;
    p2.reserved = 0;
    p2.lastChange = 0;
    s.products.push_back(p2);

    Order o1;
    o1.id = "O1";
    o1.placedAt = 202612171800LL;
    o1.deadline = 202612181800LL;
    o1.urgency = 3;
    o1.state = OrderState::WaitingStock;
    s.orders.push_back(o1);

    Order o2;
    o2.id = "O2";
    o2.placedAt = 202612171900LL;
    o2.deadline = 202612191900LL;
    o2.urgency = 1;
    o2.state = OrderState::Cancelled;
    s.orders.push_back(o2);

    OrderItemRow it1;
    it1.orderId = "O1";
    it1.productId = "P1";
    it1.quantity = 25;
    s.items.push_back(it1);

    return s;
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cout << "Thieu thu muc tam\n";
        return 1;
    }
    const std::string dir = argv[1];
    std::string err;

    // 1. Không có file nào -> NoData, không đổi state
    removeAllFour(dir);
    SystemState sNoData = makeSampleState();
    CHECK(loadState(dir, sNoData, err) == LoadResult::NoData);
    CHECK(sNoData.products.size() == 2);
    CHECK(sNoData.recentLimit == 7);

    // 2. Lưu rồi nạp lại giống hệt từng trường, có tiếng Việt có dấu và khoảng trắng
    SystemState saved = makeSampleState();
    CHECK(saveState(dir, saved, err));
    CHECK(err.empty());

    SystemState loaded;
    CHECK(loadState(dir, loaded, err) == LoadResult::Loaded);
    CHECK(err.empty());
    CHECK(loaded.recentLimit == saved.recentLimit);
    CHECK(loaded.recentProductIds.size() == 2);
    CHECK(loaded.recentProductIds[0] == "P2");
    CHECK(loaded.recentProductIds[1] == "P1");
    CHECK(loaded.products.size() == 2);
    CHECK(loaded.products[0].id == "P1");
    CHECK(loaded.products[0].name == "Sữa tươi không đường");
    CHECK(loaded.products[0].onHand == 500);
    CHECK(loaded.products[0].reserved == 25);
    CHECK(loaded.products[0].lastChange == 202612172000LL);
    CHECK(loaded.products[1].name == "Bánh mì đặc biệt");
    CHECK(loaded.orders.size() == 2);
    CHECK(loaded.orders[0].state == OrderState::WaitingStock);
    CHECK(loaded.orders[0].urgency == 3);
    CHECK(loaded.orders[1].state == OrderState::Cancelled);
    CHECK(loaded.items.size() == 1);
    CHECK(loaded.items[0].orderId == "O1");
    CHECK(loaded.items[0].productId == "P1");
    CHECK(loaded.items[0].quantity == 25);

    // 3. Thiếu một file -> Failed
    std::remove(joinPath(dir, "recent.csv").c_str());
    SystemState sMissing;
    CHECK(loadState(dir, sMissing, err) == LoadResult::Failed);
    CHECK(!err.empty());

    // 4. CRLF + BOM UTF-8 + dòng trống
    const std::string bom = "\xEF\xBB\xBF";
    writeRaw(dir, "products.csv",
             bom + "product_id,name,on_hand,reserved,last_change\r\n"
             "\r\n"
             "P1,Nuoc suoi,10,2,202601010000\r\n");
    writeRaw(dir, "orders.csv",
             bom + "order_id,placed_at,deadline,urgency,state\r\n"
             "O1,202601010000,202601020000,1,2\r\n");
    writeRaw(dir, "order_items.csv",
             bom + "order_id,product_id,quantity\r\n"
             "O1,P1,2\r\n");
    writeRaw(dir, "recent.csv",
             bom + "limit,10\r\n"
             "\r\n"
             "P1\r\n");
    SystemState sBom;
    CHECK(loadState(dir, sBom, err) == LoadResult::Loaded);
    CHECK(sBom.products.size() == 1);
    CHECK(sBom.products[0].name == "Nuoc suoi");
    CHECK(sBom.orders[0].state == OrderState::Completed);
    CHECK(sBom.recentProductIds.size() == 1);

    // 5. Sai tiêu đề
    writeValidFour(dir);
    writeRaw(dir, "products.csv", "id,name,on_hand,reserved,last_change\n");
    SystemState sBadHeader;
    CHECK(loadState(dir, sBadHeader, err) == LoadResult::Failed);
    CHECK(err.find("products.csv:1:") == 0);

    // 6. Số sai từng kiểu: 12abc, ô rỗng, 1.5, " 5", tràn long long
    const char* badNums[5] = {"12abc", "", "1.5", " 5", "99999999999999999999"};
    for (int i = 0; i < 5; ++i) {
        writeValidFour(dir);
        writeRaw(dir, "order_items.csv",
                 std::string("order_id,product_id,quantity\nO1,P1,") + badNums[i] + "\n");
        SystemState sBadNum;
        CHECK(loadState(dir, sBadNum, err) == LoadResult::Failed);
        CHECK(err.find("order_items.csv:2:") == 0);
    }

    // 7. state = 4 -> Failed
    writeValidFour(dir);
    writeRaw(dir, "orders.csv",
             "order_id,placed_at,deadline,urgency,state\n"
             "O1,202601011000,202601021000,2,4\n");
    SystemState sBadState;
    CHECK(loadState(dir, sBadState, err) == LoadResult::Failed);
    CHECK(err.find("orders.csv:2:") == 0);

    // 8. Thiếu cột và thừa cột
    writeValidFour(dir);
    writeRaw(dir, "orders.csv",
             "order_id,placed_at,deadline,urgency,state\n"
             "O1,202601011000,202601021000,2\n");
    SystemState sFewCols;
    CHECK(loadState(dir, sFewCols, err) == LoadResult::Failed);
    CHECK(err.find("orders.csv:2:") == 0);

    writeValidFour(dir);
    writeRaw(dir, "orders.csv",
             "order_id,placed_at,deadline,urgency,state\n"
             "O1,202601011000,202601021000,2,1,extra\n");
    SystemState sManyCols;
    CHECK(loadState(dir, sManyCols, err) == LoadResult::Failed);
    CHECK(err.find("orders.csv:2:") == 0);

    // 9. state không đổi sau khi Failed
    writeValidFour(dir);
    writeRaw(dir, "recent.csv", "limit,abc\n");
    SystemState sKeep = makeSampleState();
    CHECK(loadState(dir, sKeep, err) == LoadResult::Failed);
    CHECK(err.find("recent.csv:1:") == 0);
    CHECK(sKeep.products.size() == 2);
    CHECK(sKeep.orders.size() == 2);
    CHECK(sKeep.items.size() == 1);
    CHECK(sKeep.recentLimit == 7);

    // 10. Thư mục không tồn tại -> saveState trả về false và có thông báo
    SystemState sSave = makeSampleState();
    CHECK(!saveState(joinPath(dir, "thu_muc_khong_ton_tai"), sSave, err));
    CHECK(!err.empty());

#ifdef _WIN32
    // 11. orders.csv đang bị chương trình khác mở (ví dụ Excel): lưu phải thất bại
    //     và cả 4 file cũ còn nguyên, không trộn file mới với file cũ.
    const char* names[4] = {"products.csv", "orders.csv", "order_items.csv", "recent.csv"};
    for (int locked = 0; locked < 4; ++locked) {
        writeValidFour(dir);
        std::ifstream holder(joinPath(dir, names[locked]).c_str());
        CHECK(holder.is_open());
        CHECK(!saveState(dir, makeSampleState(), err));
        CHECK(!err.empty());
        holder.close();
        SystemState old;
        CHECK(loadState(dir, old, err) == LoadResult::Loaded);
        CHECK(old.products.size() == 1 && old.orders.size() == 1);
        CHECK(old.items.size() == 1 && old.recentLimit == 5);
    }
    CHECK(saveState(dir, makeSampleState(), err));  // hết khóa thì lưu lại được
    CHECK(loadState(dir, loaded, err) == LoadResult::Loaded && loaded.products.size() == 2);

    // 12. File chỉ đọc: từ chối ngay, gỡ thuộc tính thì lưu lại được.
    writeValidFour(dir);
    const std::string readOnly = joinPath(dir, "orders.csv");
    SetFileAttributesA(readOnly.c_str(), FILE_ATTRIBUTE_READONLY);
    CHECK(!saveState(dir, makeSampleState(), err));
    CHECK(!saveState(dir, makeSampleState(), err));
    SetFileAttributesA(readOnly.c_str(), FILE_ATTRIBUTE_NORMAL);
    CHECK(saveState(dir, makeSampleState(), err));
#endif

    // 13. Chương trình bị tắt giữa lúc lưu, sau khi đã dời a file cũ sang .bak và đặt
    //     b file mới vào chỗ. Lần nạp sau phải trả về đủ 4 file cũ và có ghi chú.
    const char* all[4] = {"products.csv", "orders.csv", "order_items.csv", "recent.csv"};
    const int crash[6][2] = {{1, 0}, {3, 0}, {4, 0}, {4, 1}, {4, 2}, {4, 3}};
    for (int c = 0; c < 6; ++c) {
        writeValidFour(dir);
        for (int i = 0; i < crash[c][0]; ++i) {
            const std::string path = joinPath(dir, all[i]);
            CHECK(std::rename(path.c_str(), (path + ".bak").c_str()) == 0);
        }
        for (int i = 0; i < crash[c][1]; ++i) writeRaw(dir, all[i], "du lieu moi");
        SystemState back;
        CHECK(loadState(dir, back, err) == LoadResult::Loaded);
        CHECK(!err.empty());
        CHECK(back.products.size() == 1 && back.orders.size() == 1 && back.recentLimit == 5);
        CHECK(loadState(dir, back, err) == LoadResult::Loaded && err.empty());
    }

    // 14. Lưu và nạp trạng thái rỗng (chưa có sản phẩm, đơn hàng, danh sách gần đây)
    {
        removeAllFour(dir);
        SystemState emptyState;
        emptyState.recentLimit = 10;
        CHECK(saveState(dir, emptyState, err));
        CHECK(err.empty());
        SystemState loadedEmpty = makeSampleState();
        CHECK(loadState(dir, loadedEmpty, err) == LoadResult::Loaded);
        CHECK(err.empty());
        CHECK(loadedEmpty.products.empty() && loadedEmpty.orders.empty());
        CHECK(loadedEmpty.items.empty() && loadedEmpty.recentProductIds.empty());
        CHECK(loadedEmpty.recentLimit == 10);
    }

    // 15. Lưu và nạp đủ cả 4 trạng thái đơn (WaitingStock, Pending, Completed, Cancelled)
    {
        SystemState allStates;
        allStates.recentLimit = 3;
        Product p;
        p.id = "P1"; p.name = "SP mau"; p.onHand = 50; p.reserved = 5; p.lastChange = 202612180800LL;
        allStates.products.push_back(p);
        const OrderState states[4] = {
            OrderState::WaitingStock, OrderState::Pending,
            OrderState::Completed, OrderState::Cancelled
        };
        for (int i = 0; i < 4; ++i) {
            Order o;
            o.id = std::string("O") + std::to_string(i + 1);
            o.placedAt = 202612180800LL + i;
            o.deadline = 202612190800LL + i;
            o.urgency = (i % 3) + 1;
            o.state = states[i];
            allStates.orders.push_back(o);
        }
        CHECK(saveState(dir, allStates, err));
        SystemState back;
        CHECK(loadState(dir, back, err) == LoadResult::Loaded && back.orders.size() == 4);
        for (int i = 0; i < 4; ++i) {
            CHECK(back.orders[i].state == states[i]);
            CHECK(back.orders[i].urgency == (i % 3) + 1);
        }
    }

    // 16. state âm (-1) và urgency tràn phạm vi int -> Failed
    {
        writeValidFour(dir);
        writeRaw(dir, "orders.csv",
                 "order_id,placed_at,deadline,urgency,state\n"
                 "O1,202601011000,202601021000,2,-1\n");
        SystemState sNegState;
        CHECK(loadState(dir, sNegState, err) == LoadResult::Failed);
        CHECK(err.find("orders.csv:2:") == 0);

        writeValidFour(dir);
        writeRaw(dir, "orders.csv",
                 "order_id,placed_at,deadline,urgency,state\n"
                 "O1,202601011000,202601021000,2147483648,1\n");
        SystemState sBigUrg;
        CHECK(loadState(dir, sBigUrg, err) == LoadResult::Failed);
        CHECK(err.find("orders.csv:2:") == 0);
    }

    // 17. saveState từ chối chuỗi chứa dấu phẩy hoặc xuống dòng và giữ nguyên dữ liệu cũ trên đĩa
    {
        writeValidFour(dir);
        SystemState badComma = makeSampleState();
        badComma.products[0].name = "Sua, co dau phay";
        CHECK(!saveState(dir, badComma, err) && !err.empty());

        SystemState badNewline = makeSampleState();
        badNewline.orders[0].id = "O1\nO2";
        CHECK(!saveState(dir, badNewline, err) && !err.empty());

        SystemState badCR = makeSampleState();
        badCR.items[0].productId = "P1\r";
        CHECK(!saveState(dir, badCR, err) && !err.empty());

        SystemState badRecent = makeSampleState();
        badRecent.recentProductIds[0] = "P2,X";
        CHECK(!saveState(dir, badRecent, err) && !err.empty());

        SystemState intact;
        CHECK(loadState(dir, intact, err) == LoadResult::Loaded);
        CHECK(intact.products.size() == 1 && intact.products[0].id == "P1");
    }

    return finish("storage");
}
