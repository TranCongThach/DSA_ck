#include <climits>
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

static void testUpdateEdgeCases() {
    // Heap 1 phần tử: cập nhật vẫn hợp lệ.
    IndexedHeap single;
    CHECK(single.push(2, key(2, 100, 10, "DH1")));
    CHECK(single.update(2, key(1, 200, 20, "DH1")));
    CHECK(single.isValid() && single.top() == 2 && single.size() == 1);

    // Từ chối slot âm, ngoài phạm vi và slot đã bị xóa.
    CHECK(!single.update(-1, key(3, 100, 0, "X")));
    CHECK(!single.update(999, key(3, 100, 0, "X")));
    CHECK(single.remove(2));
    CHECK(!single.update(2, key(3, 100, 0, "X")));
    CHECK(single.size() == 0 && single.isValid());

    // Nút nằm giữa cây (không phải gốc, không phải lá): đi lên nửa chừng và đi xuống chọn con ưu tiên hơn.
    IndexedHeap h;
    // Cây ban đầu: gốc 0(3,100), con 1(2,200), 2(2,300), cháu của 1: 3(2,250), 4(2,220)
    CHECK(h.push(0, key(3, 100, 0, "DH0")));
    CHECK(h.push(1, key(2, 200, 0, "DH1")));
    CHECK(h.push(2, key(2, 300, 0, "DH2")));
    CHECK(h.push(3, key(2, 250, 0, "DH3")));
    CHECK(h.push(4, key(2, 220, 0, "DH4")));
    CHECK(h.isValid() && h.top() == 0);

    // Hạ nút giữa 1 xuống mức 1: phải đi xuống chọn con phải 4 (hạn 220 < 250) lên thay.
    CHECK(h.update(1, key(1, 200, 0, "DH1")));
    CHECK(h.isValid() && h.top() == 0);
    // Nâng slot 3 cùng mức 3 nhưng hạn muộn hơn gốc 0 (150 > 100): đi lên nửa chừng, không vượt gốc 0.
    CHECK(h.update(3, key(3, 150, 0, "DH3")));
    CHECK(h.isValid() && h.top() == 0);
    // Đổi tiêu chí phụ (deadline) khi giữ nguyên urgency = 3 để slot 3 vượt gốc 0.
    CHECK(h.update(3, key(3, 90, 0, "DH3")));
    CHECK(h.isValid() && h.top() == 3);

    // Kiểm tra bảng vị trí khớp hoàn toàn sau nhiều lần update bằng cách xóa một phần tử giữa rồi rút hết.
    CHECK(h.remove(4));
    CHECK(h.isValid());
    const std::vector<int> expected = {3, 0, 2, 1};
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

static void testBuildNegativeSlot() {
    IndexedHeap h;
    CHECK(h.push(4, simple(10)));
    CHECK(h.push(7, simple(5)));
    CHECK(!h.build({{2, simple(1)}, {-1, simple(2)}}));
    CHECK(h.isValid() && h.size() == 2 && !h.contains(2));
    const std::vector<int> expected = {7, 4};
    CHECK(drain(h) == expected);
}

// Khi nạp kho, chỉ các đơn đang chờ xử lý vào heap nên slot có thể cách xa nhau.
static void testBuildSparseSlots() {
    IndexedHeap h;
    CHECK(h.build({{10000, simple(9)}, {0, simple(3)}, {42, simple(6)}}));
    CHECK(h.isValid() && h.top() == 0);
    CHECK(!h.contains(1) && !h.contains(9999));
    CHECK(h.remove(10000));
    CHECK(h.push(10000, simple(1)));
    CHECK(h.isValid() && h.top() == 10000);
    const std::vector<int> expected = {10000, 0, 42};
    CHECK(drain(h) == expected);
}

static void testRemoveLastElement() {
    IndexedHeap h;
    CHECK(h.build({{5, simple(1)}, {8, simple(2)}, {3, simple(3)}}));
    CHECK(h.remove(3));
    CHECK(!h.contains(3) && !h.remove(3));
    CHECK(h.isValid() && h.size() == 2 && h.top() == 5);
    const std::vector<int> expected = {5, 8};
    CHECK(drain(h) == expected);
}

static void testPriorityTieBreak() {
    IndexedHeap h;
    // Cùng mức, hạn và giờ đặt. Thứ tự mã khác cả thứ tự thêm lẫn thứ tự slot.
    CHECK(h.push(1, key(3, 1400, 830, "DH003")));
    CHECK(h.push(7, key(3, 1400, 830, "DH001")));
    CHECK(h.push(4, key(3, 1400, 830, "DH002")));
    const std::vector<int> expected = {7, 4, 1};
    CHECK(drain(h) == expected);
}

static void testSlotLimit() {
    IndexedHeap h;
    CHECK(h.push(0, simple(5)));
    CHECK(!h.push(INT_MAX, simple(1)));
    CHECK(!h.build({{1, simple(2)}, {INT_MAX, simple(1)}}));
    CHECK(h.size() == 1 && h.top() == 0 && h.isValid());
}

int main() {
    testComparator();
    testD2Example();
    testEmptyAndInvalid();
    testRemoveMovesUp();
    testRemoveMovesDown();
    testUpdate();
    testUpdateEdgeCases();
    testBuild();
    testBuildNegativeSlot();
    testBuildSparseSlots();
    testRemoveLastElement();
    testPriorityTieBreak();
    testSlotLimit();
    return finish("indexed_heap");
}
