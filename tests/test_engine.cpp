// Test nghiệp vụ theo mã trường hợp biên E01-E22 (E01-E17 ở D2, E18-E22 ở THIET_KE.md).
#include <climits>
#include <string>
#include <vector>
#include "../src/core/engine.h"
#include "check.h"

static const Time NOW = 202612171000LL;
static const Time DUE = 202612181700LL;

typedef std::vector<OrderLine> Lines;

static OrderLine line(const std::string& id, long long quantity) {
    OrderLine l;
    l.productId = id;
    l.quantity = quantity;
    return l;
}

static void stock(Engine& e, const std::string& id, long long quantity) {
    CHECK(e.addProduct(id, "San pham " + id) == Status::Ok);
    if (quantity > 0) CHECK(e.restock(id, quantity, NOW) == Status::Ok);
}

static bool quantities(const Engine& e, const std::string& id, long long onHand, long long reserved) {
    const Product* p = e.findProduct(id);
    return p != nullptr && p->onHand == onHand && p->reserved == reserved &&
           p->available() == onHand - reserved;
}

static OrderState stateOf(const Engine& e, const std::string& id) { return e.findOrder(id)->state; }

static std::string nextId(const Engine& e) {
    const Order* o = e.nextOrder();
    return o == nullptr ? "" : o->id;
}

// Mã các đơn theo thứ tự trong danh sách, cách nhau một dấu cách.
static std::string idsOf(const std::vector<const Order*>& list) {
    std::string text;
    for (std::size_t i = 0; i < list.size(); ++i) text += (i ? " " : "") + list[i]->id;
    return text;
}

static std::string recentIds(const Engine& e) {
    std::string text;
    const std::vector<const Product*> list = e.recentProducts();
    for (std::size_t i = 0; i < list.size(); ++i) text += (i ? " " : "") + list[i]->id;
    return text;
}

static void testLookup() {
    Engine e;
    stock(e, "SP001", 100);
    CHECK(e.placeOrder("DH001", Lines{line("SP001", 20)}, NOW, DUE, 1) == Status::Ok);
    CHECK(e.findProduct("SP001")->name == "San pham SP001");
    CHECK(e.findOrder("DH001")->lines.size() == 1);
    CHECK(e.findProduct("SP999") == nullptr);  // E01
    CHECK(e.findOrder("DH999") == nullptr);
    CHECK(e.findOrder("SP001") == nullptr);    // hai loại mã tách riêng
    CHECK(e.restock("SP999", 1, NOW) == Status::NotFound);
    CHECK(e.cancelOrder("DH999") == Status::NotFound);
    CHECK(e.shipOrder("DH999", NOW) == Status::NotFound);
    CHECK(e.retryOrder("DH999") == Status::NotFound);
    CHECK(e.changeUrgency("DH999", 2) == Status::NotFound);
}

static void testReserveAndShip() {             // ví dụ 100 - 20 ở mục 3.3 của D2
    Engine e;
    stock(e, "SP001", 100);
    CHECK(e.placeOrder("DH001", Lines{line("SP001", 20)}, NOW, DUE, 1) == Status::Ok);
    CHECK(quantities(e, "SP001", 100, 20));
    CHECK(e.shipOrder("DH001", NOW) == Status::Ok);
    CHECK(quantities(e, "SP001", 80, 0));
    CHECK(stateOf(e, "DH001") == OrderState::Completed);
    CHECK(e.shipOrder("DH001", NOW) == Status::NotAllowed);  // E17
    CHECK(quantities(e, "SP001", 80, 0));
    CHECK(e.nextOrder() == nullptr);           // E03
}

static void testPriority() {                   // ví dụ mục 4.2 của D2, E02
    Engine e;
    CHECK(e.nextOrder() == nullptr);           // E03
    stock(e, "SP001", 100);
    const Lines one = Lines{line("SP001", 1)};
    const Time day = 202612170000LL;
    CHECK(e.placeOrder("DH001", one, day + 800, day + 1700, 1) == Status::Ok);
    CHECK(e.placeOrder("DH002", one, day + 900, day + 1600, 3) == Status::Ok);
    CHECK(e.placeOrder("DH003", one, day + 1000, day + 1400, 3) == Status::Ok);
    CHECK(e.placeOrder("DH004", one, day + 730, day + 1700, 1) == Status::Ok);
    CHECK(e.placeOrder("DH005", one, day + 830, day + 1400, 3) == Status::Ok);
    const std::string expected[] = {"DH005", "DH003", "DH002", "DH004", "DH001"};
    const std::vector<const Order*> five = e.nextOrders(5);   // xem trước, không lấy ra
    CHECK(five.size() == 5 && e.pendingCount() == 5);
    for (std::size_t i = 0; i < five.size(); ++i) CHECK(five[i]->id == expected[i]);
    if (five.size() == 5) {
        CHECK(priorityReason(*five[0], *five[1]) == 3);  // DH005, DH003: cùng mức, cùng hạn, đặt sớm hơn
        CHECK(priorityReason(*five[1], *five[2]) == 2);  // DH003, DH002: cùng mức, hạn sớm hơn
        CHECK(priorityReason(*five[2], *five[3]) == 1);  // DH002, DH004: mức cao hơn
        CHECK(priorityReason(*five[3], *five[4]) == 3);  // DH004, DH001: đặt 07:30 trước 08:00
    }
    for (int i = 0; i < 5; ++i) {
        CHECK(nextId(e) == expected[i]);
        CHECK(nextId(e) == expected[i]);       // chỉ xem, không lấy ra
        CHECK(e.shipOrder(expected[i], NOW) == Status::Ok);
    }
    CHECK(e.nextOrder() == nullptr);
}

static void testChangeUrgency() {
    Engine e;
    stock(e, "SP001", 10);
    const Lines one = Lines{line("SP001", 1)};
    e.placeOrder("DH001", one, NOW, DUE, 2);
    e.placeOrder("DH002", one, NOW, DUE, 2);
    CHECK(nextId(e) == "DH001");
    CHECK(e.changeUrgency("DH002", 3) == Status::Ok);        // E04, tăng
    CHECK(nextId(e) == "DH002" && e.findOrder("DH002")->urgency == 3);
    CHECK(e.changeUrgency("DH002", 1) == Status::Ok);        // E04, giảm
    CHECK(nextId(e) == "DH001");
    CHECK(e.changeUrgency("DH002", 1) == Status::Ok);        // đặt lại đúng mức cũ
    CHECK(e.changeUrgency("DH002", 0) == Status::InvalidInput);
    CHECK(e.changeUrgency("DH002", 4) == Status::InvalidInput);
    CHECK(e.findOrder("DH002")->urgency == 1);

    e.cancelOrder("DH001");
    e.shipOrder("DH002", NOW);
    CHECK(e.changeUrgency("DH001", 3) == Status::NotAllowed);  // E05
    CHECK(e.changeUrgency("DH002", 3) == Status::NotAllowed);
    CHECK(e.findOrder("DH001")->urgency == 2 && e.findOrder("DH002")->urgency == 1);

    e.placeOrder("DH003", Lines{line("SP001", 999)}, NOW, DUE, 1);
    CHECK(stateOf(e, "DH003") == OrderState::WaitingStock);
    CHECK(e.changeUrgency("DH003", 3) == Status::NotAllowed);  // E18
    CHECK(e.findOrder("DH003")->urgency == 1 && e.nextOrder() == nullptr);
}

static void testCancel() {
    Engine e;
    stock(e, "SP001", 10);
    stock(e, "SP002", 10);
    e.placeOrder("DH001", Lines{line("SP001", 4), line("SP002", 1)}, NOW, DUE, 3);
    e.placeOrder("DH002", Lines{line("SP001", 3)}, NOW, DUE, 1);
    CHECK(quantities(e, "SP001", 10, 7) && quantities(e, "SP002", 10, 1));

    CHECK(e.cancelOrder("DH001") == Status::Ok);             // E06
    CHECK(quantities(e, "SP001", 10, 3) && quantities(e, "SP002", 10, 0));
    CHECK(nextId(e) == "DH002" && e.pendingCount() == 1);
    CHECK(stateOf(e, "DH001") == OrderState::Cancelled);     // vẫn tra cứu được

    CHECK(e.cancelOrder("DH001") == Status::NotAllowed);     // E08
    CHECK(quantities(e, "SP001", 10, 3));

    e.placeOrder("DH003", Lines{line("SP001", 50)}, NOW, DUE, 1);
    CHECK(e.cancelOrder("DH003") == Status::Ok);             // E07
    CHECK(quantities(e, "SP001", 10, 3));

    e.shipOrder("DH002", NOW);
    CHECK(e.cancelOrder("DH002") == Status::NotAllowed);     // E09
    CHECK(quantities(e, "SP001", 7, 0));
    CHECK(e.shipOrder("DH001", NOW) == Status::NotAllowed);  // xuất đơn đã hủy
}

// nextOrders phải đổi đúng thứ tự sau changeUrgency, cancelOrder, shipOrder.
static void testNextOrdersAfterChanges() {
    Engine e;
    stock(e, "SP001", 100);
    const Lines one = Lines{line("SP001", 1)};
    e.placeOrder("A", one, NOW, DUE, 1);
    e.placeOrder("B", one, NOW, DUE, 2);
    e.placeOrder("C", one, NOW, DUE, 3);
    e.placeOrder("D", one, NOW, DUE - 100, 2);          // hạn sớm hơn B
    e.placeOrder("E", one, NOW, DUE - 100, 1);          // hạn sớm hơn A
    CHECK(idsOf(e.nextOrders(5)) == "C D B E A");
    CHECK(idsOf(e.nextOrders(2)) == "C D");

    CHECK(e.changeUrgency("A", 3) == Status::Ok);       // cùng mức, hạn, giờ với C: mã A nhỏ hơn
    CHECK(idsOf(e.nextOrders(5)) == "A C D B E");
    CHECK(e.changeUrgency("C", 1) == Status::Ok);       // C xuống nhóm mức 1, sau E vì hạn muộn hơn
    CHECK(idsOf(e.nextOrders(5)) == "A D B E C");
    CHECK(e.pendingCount() == 5);

    CHECK(e.cancelOrder("D") == Status::Ok);
    CHECK(idsOf(e.nextOrders(5)) == "A B E C");         // D biến mất, bốn đơn còn lại giữ thứ tự
    CHECK(e.nextOrders(5).size() == 4 && e.pendingCount() == 4);

    CHECK(e.shipOrder("A", NOW) == Status::Ok);
    CHECK(idsOf(e.nextOrders(5)) == "B E C");
    CHECK(idsOf(e.nextOrders(1)) == "B" && nextId(e) == "B");
    CHECK(stateOf(e, "A") == OrderState::Completed && stateOf(e, "D") == OrderState::Cancelled);

    // Xuất lần lượt theo đúng danh sách xem trước.
    const std::vector<const Order*> preview = e.nextOrders(10);
    std::vector<std::string> expected;
    for (std::size_t i = 0; i < preview.size(); ++i) expected.push_back(preview[i]->id);
    CHECK(expected.size() == 3);
    for (std::size_t i = 0; i < expected.size(); ++i) {
        CHECK(nextId(e) == expected[i]);
        CHECK(e.shipOrder(expected[i], NOW) == Status::Ok);
    }
    CHECK(e.nextOrders(3).empty() && e.nextOrders(0).empty() && e.nextOrders(-1).empty());
}

static void testHeapPrefix() {
    Engine e;
    CHECK(e.heapPrefix(5).empty());                     // E03: chưa có đơn
    stock(e, "SP001", 5);
    const Lines one = Lines{line("SP001", 1)};
    for (int i = 0; i < 5; ++i) {
        const std::string id = std::string("DH00") + static_cast<char>('1' + i);
        e.placeOrder(id, one, NOW, DUE - i * 100, 1 + i % 3);
    }
    e.placeOrder("DH006", Lines{line("SP001", 99)}, NOW, DUE, 3);  // chờ hàng, không vào heap
    CHECK(e.pendingCount() == 5);

    CHECK(e.heapPrefix(0).empty());
    CHECK(e.heapPrefix(-1).empty());
    const int sizes[] = {1, 2, 3, 5, 6, 100};
    for (int i = 0; i < 6; ++i) {
        const int n = sizes[i];
        const std::vector<const Order*> prefix = e.heapPrefix(n);
        CHECK(static_cast<int>(prefix.size()) == (n < e.pendingCount() ? n : e.pendingCount()));
        CHECK(!prefix.empty() && prefix[0] == e.nextOrder());   // vị trí 0 là gốc
        bool allPending = true;
        for (std::size_t j = 0; j < prefix.size(); ++j) {
            allPending = allPending && prefix[j]->state == OrderState::Pending;
        }
        CHECK(allPending);
    }
    // Đủ năm đơn, không trùng đơn nào.
    const std::vector<const Order*> all = e.heapPrefix(5);
    for (std::size_t a = 0; a < all.size(); ++a) {
        for (std::size_t b = a + 1; b < all.size(); ++b) CHECK(all[a] != all[b]);
    }
    // Sau khi bớt đơn, số phần tử và gốc vẫn khớp.
    const std::string first = all[0]->id;
    e.cancelOrder(first);
    CHECK(e.heapPrefix(10).size() == 4 && e.heapPrefix(10)[0] == e.nextOrder());
}

static void testRecent() {                     // ví dụ mục 5.3 của D2, K = 3
    Engine e;
    const std::string ids[] = {"SP001", "SP002", "SP003", "SP004"};
    for (int i = 0; i < 4; ++i) e.addProduct(ids[i], "x");
    CHECK(recentIds(e) == "");                 // E13
    CHECK(e.setRecentLimit(3) == Status::Ok);
    e.restock("SP001", 5, NOW);
    e.restock("SP002", 5, NOW);
    e.restock("SP003", 5, NOW);
    e.restock("SP001", 5, NOW);                // E10
    CHECK(recentIds(e) == "SP001 SP003 SP002");
    e.restock("SP004", 5, NOW);                // E11
    CHECK(recentIds(e) == "SP004 SP001 SP003");
    CHECK(e.findProduct("SP002") != nullptr);

    e.placeOrder("DH001", Lines{line("SP002", 1), line("SP003", 1)}, NOW, DUE, 1);
    CHECK(recentIds(e) == "SP004 SP001 SP003");  // giữ hàng không tính là biến động
    e.placeOrder("DH002", Lines{line("SP002", 1)}, NOW, DUE, 1);
    e.cancelOrder("DH002");
    CHECK(recentIds(e) == "SP004 SP001 SP003");  // hủy đơn cũng không
    e.shipOrder("DH001", NOW + 5);
    CHECK(recentIds(e) == "SP003 SP002 SP004");  // dòng cuối của đơn đứng đầu
    CHECK(e.findProduct("SP003")->lastChange == NOW + 5);

    CHECK(e.setRecentLimit(0) == Status::InvalidInput);      // E12
    CHECK(e.setRecentLimit(-1) == Status::InvalidInput);
    CHECK(e.setRecentLimit(4294967297LL) == Status::InvalidInput);  // ép về int sẽ thành 1
    CHECK(e.recentLimit() == 3);
    CHECK(e.setRecentLimit(1) == Status::Ok && recentIds(e) == "SP003");
}

static void testConstraints() {
    Engine e;
    stock(e, "SP001", 5);
    CHECK(e.addProduct("SP001", "khac") == Status::Duplicate);  // E14
    CHECK(e.findProduct("SP001")->name == "San pham SP001");
    CHECK(e.addProduct("", "x") == Status::InvalidInput);
    CHECK(e.addProduct("SP,2", "x") == Status::InvalidInput);
    CHECK(e.addProduct("SP2", "a\nb") == Status::InvalidInput);
    CHECK(e.addProduct(" SP2", "x") == Status::InvalidInput);
    CHECK(e.productCount() == 1);

    CHECK(e.restock("SP001", 0, NOW) == Status::InvalidInput);  // E20
    CHECK(e.restock("SP001", -3, NOW) == Status::InvalidInput);
    CHECK(e.restock("SP001", LLONG_MAX, NOW) == Status::InvalidInput);
    CHECK(quantities(e, "SP001", 5, 0));

    const Lines one = Lines{line("SP001", 1)};
    CHECK(e.placeOrder("DH1", Lines(), NOW, DUE, 1) == Status::InvalidInput);
    CHECK(e.placeOrder("DH1", Lines{line("SP001", 0)}, NOW, DUE, 1) == Status::InvalidInput);   // E15
    CHECK(e.placeOrder("DH1", Lines{line("SP001", -1)}, NOW, DUE, 1) == Status::InvalidInput);
    CHECK(e.placeOrder("DH1", Lines{line("SP001", 1), line("SP9", 1)}, NOW, DUE, 1) == Status::NotFound);  // E21
    CHECK(e.placeOrder("DH1", one, DUE, NOW, 1) == Status::InvalidInput);                       // E22
    CHECK(e.placeOrder("DH1", one, NOW, 202602300000LL, 1) == Status::InvalidInput);
    CHECK(e.placeOrder("DH1", one, NOW, DUE, 0) == Status::InvalidInput);
    CHECK(e.placeOrder("", one, NOW, DUE, 1) == Status::InvalidInput);
    CHECK(e.orderCount() == 0 && quantities(e, "SP001", 5, 0));

    CHECK(e.placeOrder("DH1", one, NOW, NOW, 1) == Status::Ok);  // hạn trùng giờ đặt: được
    CHECK(e.placeOrder("DH1", one, NOW, DUE, 1) == Status::Duplicate);  // E14
    CHECK(quantities(e, "SP001", 5, 1));
}

static void testPartialAndMerge() {
    Engine e;
    stock(e, "SP001", 5);
    stock(e, "SP002", 1);
    e.placeOrder("DH1", Lines{line("SP001", 2), line("SP002", 2)}, NOW, DUE, 3);  // E16
    CHECK(stateOf(e, "DH1") == OrderState::WaitingStock);
    CHECK(quantities(e, "SP001", 5, 0) && quantities(e, "SP002", 1, 0));
    CHECK(e.nextOrder() == nullptr);

    e.placeOrder("DH2", Lines{line("SP001", 3), line("SP001", 3)}, NOW, DUE, 1);  // E19: tổng 6 > 5
    CHECK(stateOf(e, "DH2") == OrderState::WaitingStock);
    CHECK(e.findOrder("DH2")->lines.size() == 1 && e.findOrder("DH2")->lines[0].quantity == 6);
    e.placeOrder("DH3", Lines{line("SP001", 2), line("SP002", 1), line("SP001", 1)}, NOW, DUE, 1);
    CHECK(stateOf(e, "DH3") == OrderState::Pending && quantities(e, "SP001", 5, 3));

    CHECK(e.retryOrder("DH1") == Status::NotAllowed);        // vẫn thiếu
    CHECK(e.retryOrder("DH3") == Status::NotAllowed);        // đã giữ hàng rồi
    CHECK(quantities(e, "SP001", 5, 3) && quantities(e, "SP002", 1, 1));
    e.restock("SP002", 5, NOW);
    CHECK(stateOf(e, "DH1") == OrderState::WaitingStock);    // nhập kho không tự giữ hàng
    CHECK(e.retryOrder("DH1") == Status::Ok);
    CHECK(quantities(e, "SP001", 5, 5) && quantities(e, "SP002", 6, 3));
    CHECK(nextId(e) == "DH1");
    CHECK(e.shipOrder("DH2", NOW) == Status::NotAllowed);    // chưa giữ hàng thì không xuất
}

static void testTime() {
    CHECK(isValidTime(202612312359LL));
    CHECK(isValidTime(202802290000LL));
    CHECK(!isValidTime(202702290000LL));
    CHECK(!isValidTime(202613010000LL));
    CHECK(!isValidTime(202600010000LL));
    CHECK(!isValidTime(202604310000LL));
    CHECK(!isValidTime(202612172400LL));
    CHECK(!isValidTime(202612171060LL));
    CHECK(!isValidTime(0) && !isValidTime(-202612171000LL) && !isValidTime(LLONG_MAX));
}

static void testExportImport() {
    Engine a;
    stock(a, "SP001", 10);
    stock(a, "SP002", 10);
    a.placeOrder("DH1", Lines{line("SP001", 2), line("SP002", 3)}, NOW, DUE, 1);
    a.placeOrder("DH2", Lines{line("SP001", 4)}, NOW, DUE, 3);
    a.placeOrder("DH3", Lines{line("SP001", 99)}, NOW, DUE, 3);
    a.placeOrder("DH4", Lines{line("SP002", 1)}, NOW, DUE, 2);
    a.shipOrder("DH4", NOW);
    const SystemState good = a.exportState();

    Engine b;
    std::string error;
    b.addProduct("CU", "du lieu cu");
    CHECK(b.importState(good, error));
    CHECK(b.findProduct("CU") == nullptr);                   // thay toàn bộ
    CHECK(quantities(b, "SP001", 10, 6) && quantities(b, "SP002", 9, 3));
    CHECK(nextId(b) == "DH2" && b.pendingCount() == 2 && recentIds(b) == recentIds(a));
    CHECK(b.findOrder("DH1")->lines.size() == 2);
    CHECK(b.cancelOrder("DH2") == Status::Ok && nextId(b) == "DH1");  // chạy tiếp được

    SystemState bad = good;
    bad.products[0].reserved += 1;                           // lệch với các đơn
    CHECK(!b.importState(bad, error) && !error.empty());
    CHECK(nextId(b) == "DH1" && b.orderCount() == 4);        // giữ dữ liệu cũ

    bad = good; bad.products[1].id = "SP001";                CHECK(!b.importState(bad, error));
    bad = good; bad.products[0].onHand = -1;                 CHECK(!b.importState(bad, error));
    bad = good; bad.products[0].onHand = 3;                  CHECK(!b.importState(bad, error));
    bad = good; bad.orders[1].id = "DH1";                    CHECK(!b.importState(bad, error));
    bad = good; bad.orders[0].urgency = 9;                   CHECK(!b.importState(bad, error));
    bad = good; bad.orders[0].deadline = 5;                  CHECK(!b.importState(bad, error));
    bad = good; bad.items[0].orderId = "KHONG";              CHECK(!b.importState(bad, error));
    bad = good; bad.items[0].productId = "KHONG";            CHECK(!b.importState(bad, error));
    bad = good; bad.items[0].quantity = 0;                   CHECK(!b.importState(bad, error));
    bad = good; bad.items[1] = bad.items[0];                 CHECK(!b.importState(bad, error));
    bad = good; bad.items.clear();                           CHECK(!b.importState(bad, error));
    bad = good; bad.recentLimit = 0;                         CHECK(!b.importState(bad, error));
    bad = good; bad.recentProductIds.push_back("KHONG");     CHECK(!b.importState(bad, error));
    bad = good; bad.recentProductIds.push_back("SP001");     CHECK(!b.importState(bad, error));
    bad = good; bad.recentLimit = 1;                         CHECK(!b.importState(bad, error));
    CHECK(b.importState(good, error) && error.empty());
}

int main() {
    testLookup();
    testReserveAndShip();
    testPriority();
    testChangeUrgency();
    testNextOrdersAfterChanges();
    testHeapPrefix();
    testCancel();
    testRecent();
    testConstraints();
    testPartialAndMerge();
    testTime();
    testExportImport();
    return finish("engine E01-E22");
}
