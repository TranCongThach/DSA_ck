#include <string>
#include <vector>
#include "../src/core/indexed_heap.h"
#include "check.h"

static PriorityKey key(int urgency, Time deadline, Time placedAt, const std::string& id) {
    PriorityKey k;
    k.urgency = urgency;
    k.deadline = deadline;
    k.placedAt = placedAt;
    k.orderId = id;
    return k;
}

// Khóa chỉ khác nhau ở hạn giao: số nhỏ được xử lý trước.
static PriorityKey simple(int deadline) { return key(1, deadline, 0, "X"); }

static std::vector<int> drain(IndexedHeap& h) {
    std::vector<int> order;
    while (h.size() > 0) {
        const int slot = h.top();
        order.push_back(slot);
        if (!h.remove(slot) || !h.isValid()) break;
    }
    return order;
}

static void testComparator() {
    const PriorityKey base = key(2, 1600, 900, "DH002");
    CHECK(before(key(3, 1700, 1000, "DH009"), base));   // khẩn cấp hơn thắng dù hạn muộn hơn
    CHECK(before(key(2, 1500, 1000, "DH009"), base));   // hạn sớm hơn
    CHECK(before(key(2, 1600, 800, "DH009"), base));    // đặt trước
    CHECK(before(key(2, 1600, 900, "DH001"), base));    // mã nhỏ hơn
    CHECK(!before(base, base));
    CHECK(!before(base, key(2, 1600, 900, "DH001")));
}

static void testD2Example() {                           // ví dụ mục 4.2 của D2
    IndexedHeap h;
    CHECK(h.push(1, key(1, 1700, 800, "DH001")));
    CHECK(h.push(2, key(3, 1600, 900, "DH002")));
    CHECK(h.push(3, key(3, 1400, 1000, "DH003")));
    CHECK(h.push(4, key(1, 1700, 730, "DH004")));
    CHECK(h.push(5, key(3, 1400, 830, "DH005")));
    CHECK(h.isValid());
    const std::vector<int> expected = {5, 3, 2, 4, 1};
    CHECK(drain(h) == expected);
}

static void testEmptyAndInvalid() {
    IndexedHeap h;
    CHECK(h.top() == -1);                               // E03
    CHECK(!h.remove(0));
    CHECK(!h.update(0, simple(1)));
    CHECK(!h.contains(-1));
    CHECK(!h.push(-1, simple(1)));
    CHECK(h.push(4, simple(1)));
    CHECK(!h.push(4, simple(2)));                       // một đơn không vào hai lần
    CHECK(h.size() == 1);
    CHECK(h.remove(4));
    CHECK(!h.remove(4));
    CHECK(h.top() == -1);
    CHECK(h.push(4, simple(3)));                        // vào lại sau khi ra
}

// Xóa giữa heap mà phần tử thế chỗ phải đi LÊN.
//            1
//       10       2
//     11  12    3  4        xóa 11, phần tử cuối là 4 < 10
static void testRemoveMovesUp() {
    IndexedHeap h;
    const int values[] = {1, 10, 2, 11, 12, 3, 4};
    for (int i = 0; i < 7; ++i) h.push(i, simple(values[i]));
    CHECK(h.remove(3));
    CHECK(h.isValid());
    const std::vector<int> expected = {0, 2, 5, 6, 1, 4};
    CHECK(drain(h) == expected);
}

// Xóa giữa heap mà phần tử thế chỗ phải đi XUỐNG.
static void testRemoveMovesDown() {
    IndexedHeap h;
    const int values[] = {1, 2, 3, 4, 5, 6, 7};
    for (int i = 0; i < 7; ++i) h.push(i, simple(values[i]));
    CHECK(h.remove(1));
    CHECK(h.isValid());
    const std::vector<int> expected = {0, 2, 3, 4, 5, 6};
    CHECK(drain(h) == expected);
}

static void testUpdate() {
    IndexedHeap h;
    for (int i = 0; i < 7; ++i) h.push(i, key(2, 100 + i, 0, "X"));
    CHECK(h.update(6, key(3, 106, 0, "X")));            // tăng ưu tiên: đi lên
    CHECK(h.isValid() && h.top() == 6);
    CHECK(h.update(6, key(1, 106, 0, "X")));            // hạ ưu tiên: đi xuống
    CHECK(h.isValid() && h.top() == 0);
    CHECK(h.update(3, key(2, 103, 0, "X")));            // không đổi gì
    const std::vector<int> expected = {0, 1, 2, 3, 4, 5, 6};
    CHECK(drain(h) == expected);
}

static void testBuild() {
    std::vector<HeapItem> items;
    for (int i = 0; i < 1000; ++i) {
        HeapItem item;
        item.slot = i;
        item.key = simple((i * 7919) % 1000);           // hoán vị của 0..999
        items.push_back(item);
    }
    IndexedHeap h;
    h.push(5000, simple(0));                            // build phải thay nội dung cũ
    CHECK(h.build(items));
    CHECK(h.size() == 1000 && h.isValid() && !h.contains(5000));
    const std::vector<int> order = drain(h);
    bool sorted = order.size() == 1000;
    for (int i = 0; sorted && i < 1000; ++i) sorted = (order[i] * 7919) % 1000 == i;
    CHECK(sorted);

    CHECK(h.build(std::vector<HeapItem>()));
    CHECK(h.top() == -1);

    h.push(1, simple(1));
    items.push_back(items[0]);
    CHECK(!h.build(items));                             // trùng slot: từ chối
    CHECK(h.size() == 1 && h.top() == 1 && h.isValid());  // và giữ nguyên
}

int main() {
    testComparator();
    testD2Example();
    testEmptyAndInvalid();
    testRemoveMovesUp();
    testRemoveMovesDown();
    testUpdate();
    testBuild();
    return finish("indexed_heap");
}
