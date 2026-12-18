#include "../bench/data_gen.h"
#include "../src/core/engine.h"
#include "check.h"

#include <chrono>
#include <map>
#include <set>

namespace {

bool isValidTimeInDayRange(Time t, int minDay, int maxDay) {
    long long year = t / 100000000LL;
    long long month = (t / 1000000LL) % 100;
    long long day = (t / 10000LL) % 100;
    long long hour = (t / 100LL) % 100;
    long long minute = t % 100;
    return year == 2026 && month == 12
        && day >= minDay && day <= maxDay
        && hour >= 0 && hour <= 23
        && minute >= 0 && minute <= 59;
}

bool statesEqual(const SystemState& a, const SystemState& b) {
    if (a.products.size() != b.products.size() ||
        a.orders.size() != b.orders.size() ||
        a.items.size() != b.items.size() ||
        a.recentLimit != b.recentLimit ||
        a.recentProductIds != b.recentProductIds) {
        return false;
    }
    for (size_t i = 0; i < a.products.size(); ++i) {
        if (a.products[i].id != b.products[i].id ||
            a.products[i].name != b.products[i].name ||
            a.products[i].onHand != b.products[i].onHand ||
            a.products[i].reserved != b.products[i].reserved ||
            a.products[i].lastChange != b.products[i].lastChange) {
            return false;
        }
    }
    for (size_t i = 0; i < a.orders.size(); ++i) {
        if (a.orders[i].id != b.orders[i].id ||
            a.orders[i].placedAt != b.orders[i].placedAt ||
            a.orders[i].deadline != b.orders[i].deadline ||
            a.orders[i].urgency != b.orders[i].urgency ||
            a.orders[i].state != b.orders[i].state) {
            return false;
        }
    }
    for (size_t i = 0; i < a.items.size(); ++i) {
        if (a.items[i].orderId != b.items[i].orderId ||
            a.items[i].productId != b.items[i].productId ||
            a.items[i].quantity != b.items[i].quantity) {
            return false;
        }
    }
    return true;
}

}  // namespace

int main() {
    // Kiểm tra định dạng mã.
    CHECK(productCode(1) == "SP0000001");
    CHECK(productCode(42) == "SP0000042");
    CHECK(orderCode(1) == "DH0000001");
    CHECK(orderCode(100000) == "DH0100000");

    // Kiểm tra cùng seed giống nhau, khác seed khác nhau.
    SystemState s1 = makeState(50, 100, 12345u);
    SystemState s2 = makeState(50, 100, 12345u);
    SystemState s3 = makeState(50, 100, 54321u);
    CHECK(statesEqual(s1, s2));
    CHECK(!statesEqual(s1, s3));

    // Kiểm tra số lượng, tính duy nhất, reserved, thời gian, thuộc tính đơn và sản phẩm.
    CHECK(s1.products.size() == 50);
    CHECK(s1.orders.size() == 100);
    CHECK(s1.items.size() >= 100 && s1.items.size() <= 300);
    CHECK(s1.recentLimit == DEFAULT_RECENT_LIMIT);
    CHECK(s1.recentProductIds.empty());

    std::set<std::string> productIds;
    std::map<std::string, long long> expectedReserved;
    for (size_t i = 0; i < s1.products.size(); ++i) {
        const Product& p = s1.products[i];
        productIds.insert(p.id);
        expectedReserved[p.id] = 0;
        CHECK(p.id.size() == 9 && p.id.substr(0, 2) == "SP");
        CHECK(p.name.find(',') == std::string::npos);
        CHECK(p.lastChange == 0);
        CHECK(p.onHand >= p.reserved && p.onHand <= p.reserved + 200);
    }
    CHECK(productIds.size() == 50);

    std::set<std::string> orderIds;
    for (size_t i = 0; i < s1.orders.size(); ++i) {
        const Order& o = s1.orders[i];
        orderIds.insert(o.id);
        CHECK(o.id.size() == 9 && o.id.substr(0, 2) == "DH");
        CHECK(o.lines.empty());
        CHECK(o.state == OrderState::Pending);
        CHECK(o.urgency >= MIN_URGENCY && o.urgency <= MAX_URGENCY);
        CHECK(isValidTimeInDayRange(o.placedAt, 1, 15));
        CHECK(isValidTimeInDayRange(o.deadline, 16, 31));
        CHECK(o.placedAt < o.deadline);
    }
    CHECK(orderIds.size() == 100);

    std::map<std::string, std::set<std::string>> orderProducts;
    for (size_t i = 0; i < s1.items.size(); ++i) {
        const OrderItemRow& row = s1.items[i];
        CHECK(orderIds.count(row.orderId) == 1);
        CHECK(productIds.count(row.productId) == 1);
        CHECK(row.quantity >= 1 && row.quantity <= 5);
        CHECK(orderProducts[row.orderId].insert(row.productId).second);
        expectedReserved[row.productId] += row.quantity;
    }

    for (std::set<std::string>::const_iterator it = orderIds.begin(); it != orderIds.end(); ++it) {
        size_t cnt = orderProducts[*it].size();
        CHECK(cnt >= 1 && cnt <= 3);
    }

    for (size_t i = 0; i < s1.products.size(); ++i) {
        const Product& p = s1.products[i];
        CHECK(p.reserved == expectedReserved[p.id]);
    }

    // Trường hợp 1 sản phẩm: mỗi đơn chỉ có đúng 1 dòng sản phẩm đó.
    SystemState oneProd = makeState(1, 20, 77u);
    CHECK(oneProd.products.size() == 1);
    CHECK(oneProd.orders.size() == 20);
    CHECK(oneProd.items.size() == 20);
    long long totalQty = 0;
    for (size_t i = 0; i < oneProd.items.size(); ++i) {
        CHECK(oneProd.items[i].productId == oneProd.products[0].id);
        totalQty += oneProd.items[i].quantity;
    }
    CHECK(oneProd.products[0].reserved == totalQty);

    // Trường hợp 0 đơn.
    SystemState zeroOrders = makeState(10, 0, 88u);
    CHECK(zeroOrders.products.size() == 10);
    CHECK(zeroOrders.orders.empty());
    CHECK(zeroOrders.items.empty());
    for (size_t i = 0; i < zeroOrders.products.size(); ++i) {
        CHECK(zeroOrders.products[i].reserved == 0);
    }

    // Trường hợp 0 sản phẩm (dù orderCount > 0 vẫn không có đơn nào).
    SystemState zeroProds = makeState(0, 15, 99u);
    CHECK(zeroProds.products.empty());
    CHECK(zeroProds.orders.empty());
    CHECK(zeroProds.items.empty());

    // Dữ liệu sinh ra phải được Engine chấp nhận (mã duy nhất, reserved khớp các đơn chờ xử lý).
    {
        SystemState big = makeState(2000, 2000, 2026u);
        Engine engine;
        std::string error;
        CHECK(engine.importState(big, error));
        CHECK(error.empty());
        CHECK(engine.productCount() == 2000);
        CHECK(engine.orderCount() == 2000);
        CHECK(engine.pendingCount() == 2000);
    }

    // Kiểm tra hiệu năng 100.000 sản phẩm + 100.000 đơn.
    auto t0 = std::chrono::steady_clock::now();
    SystemState large = makeState(100000, 100000, 2026u);
    auto t1 = std::chrono::steady_clock::now();
    double elapsedSec = std::chrono::duration<double>(t1 - t0).count();
    CHECK(large.products.size() == 100000);
    CHECK(large.orders.size() == 100000);
    CHECK(elapsedSec < 30.0);  // ngưỡng rộng để máy chậm hay chạy song song không báo lỗi giả

    return finish("data_gen");
}
