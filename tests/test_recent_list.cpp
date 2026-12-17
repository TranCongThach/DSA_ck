#include <vector>
#include "../src/core/recent_list.h"
#include "check.h"

typedef std::vector<int> Slots;

static void testD2Example() {                       // ví dụ mục 5.3 của D2, K = 3
    RecentList r(3);
    CHECK(r.items().empty());                       // E13
    r.touch(1);
    CHECK((r.items() == Slots{1}));
    r.touch(2);
    CHECK((r.items() == Slots{2, 1}));
    r.touch(3);
    CHECK((r.items() == Slots{3, 2, 1}));
    r.touch(1);                                     // E10: đang ở cuối
    CHECK((r.items() == Slots{1, 3, 2}));
    r.touch(4);                                     // E11
    CHECK((r.items() == Slots{4, 1, 3}));
    CHECK(r.size() == 3 && r.isValid());
}

static void testTouchPositions() {
    RecentList r(3);
    r.touch(1);
    r.touch(2);
    r.touch(3);
    r.touch(3);                                     // đang ở đầu
    CHECK((r.items() == Slots{3, 2, 1}) && r.isValid());
    r.touch(2);                                     // đang ở giữa
    CHECK((r.items() == Slots{2, 3, 1}) && r.isValid());
    r.touch(9);
    r.touch(1);                                     // đã bị loại, vào lại
    CHECK((r.items() == Slots{1, 9, 2}) && r.isValid());
}

static void testLimit() {
    RecentList r(5);
    for (int i = 0; i < 5; ++i) r.touch(i);
    CHECK(!r.setLimit(0));                          // E12
    CHECK(!r.setLimit(-2));
    CHECK(r.limit() == 5 && r.size() == 5);
    CHECK(r.setLimit(2));
    CHECK((r.items() == Slots{4, 3}) && r.isValid());
    CHECK(r.setLimit(4));                           // tăng K không hồi lại mục đã loại
    CHECK((r.items() == Slots{4, 3}));
    r.touch(0);
    CHECK((r.items() == Slots{0, 4, 3}) && r.isValid());
}

static void testLimitOne() {
    RecentList r(1);
    r.touch(7);
    r.touch(8);
    CHECK((r.items() == Slots{8}) && r.isValid());
    r.touch(8);
    CHECK((r.items() == Slots{8}) && r.isValid());
}

static void testSwap() {
    RecentList a(3), b(2);
    a.touch(1);
    b.touch(5);
    b.touch(6);
    a.swap(b);
    CHECK((a.items() == Slots{6, 5}) && a.limit() == 2 && a.isValid());
    CHECK((b.items() == Slots{1}) && b.limit() == 3 && b.isValid());
}

int main() {
    testD2Example();
    testTouchPositions();
    testLimit();
    testLimitOne();
    testSwap();
    return finish("recent_list");
}
