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

static void testDecidingCriterion() {
    const PriorityKey base = key(2, 1600, 900, "DH002");
    CHECK(decidingCriterion(key(3, 1700, 1000, "DH009"), base) == 1);
    CHECK(decidingCriterion(key(2, 1500, 1000, "DH009"), base) == 2);
    CHECK(decidingCriterion(key(2, 1600, 800, "DH009"), base) == 3);
    CHECK(decidingCriterion(key(2, 1600, 900, "DH001"), base) == 4);
    CHECK(decidingCriterion(base, base) == 0);
}

static void testTopK() {
    IndexedHeap h;
    CHECK(h.topK(3).empty());                           // heap rỗng
    h.push(1, key(1, 1700, 800, "DH001"));              // ví dụ mục 4.2 của D2
    h.push(2, key(3, 1600, 900, "DH002"));
    h.push(3, key(3, 1400, 1000, "DH003"));
    h.push(4, key(1, 1700, 730, "DH004"));
    h.push(5, key(3, 1400, 830, "DH005"));
    CHECK(h.topK(5) == (std::vector<int>{5, 3, 2, 4, 1}));
    CHECK(h.topK(2) == (std::vector<int>{5, 3}));
    CHECK(h.topK(9).size() == 5);                       // k lớn hơn số đơn
    CHECK(h.topK(0).empty() && h.topK(-1).empty());
    CHECK(h.size() == 5 && h.top() == 5 && h.isValid());  // heap không đổi
    CHECK(h.slotAt(0) == 5 && h.slotAt(-1) == -1 && h.slotAt(5) == -1);

    // So với cách lấy ra lần lượt trên 500 khóa giả ngẫu nhiên, có khóa trùng mức và trùng hạn.
    IndexedHeap big;
    unsigned seed = 12345;
    for (int slot = 0; slot < 500; ++slot) {
        seed = seed * 1103515245u + 12345u;
        const int urgency = 1 + static_cast<int>((seed >> 16) % 3);
        const int deadline = static_cast<int>((seed >> 8) % 20);
        std::string id = "DH000";                       // mã duy nhất, không dùng to_string
        id[2] = static_cast<char>('0' + slot / 100);
        id[3] = static_cast<char>('0' + slot / 10 % 10);
        id[4] = static_cast<char>('0' + slot % 10);
        big.push(slot, key(urgency, deadline, slot % 7, id));
    }
    const std::vector<int> top100 = big.topK(100);
    CHECK(big.size() == 500 && big.isValid());
    const std::vector<int> drained = drain(big);
    CHECK(top100.size() == 100 && drained.size() == 500);
    CHECK(std::vector<int>(drained.begin(), drained.begin() + 100) == top100);
}

// Khóa giả ngẫu nhiên cho slot, hay trùng mức và hạn; mã đơn theo slot nên không có hai khóa bằng nhau.
static PriorityKey randomKey(int slot, unsigned& seed) {
    seed = seed * 1103515245u + 12345u;
    std::string id = "DH000";
    id[2] = static_cast<char>('0' + slot / 100 % 10);
    id[3] = static_cast<char>('0' + slot / 10 % 10);
    id[4] = static_cast<char>('0' + slot % 10);
    return key(1 + static_cast<int>((seed >> 16) % 3), static_cast<int>((seed >> 8) % 15), slot % 5, id);
}

// topK(k) phải trùng min(k, n) phần tử đầu khi lấy ra lần lượt từ một bản sao,
// và không làm đổi heap gốc.
static bool topKMatchesDrain(const IndexedHeap& h, int k) {
    IndexedHeap copy = h;
    const std::vector<int> all = drain(copy);
    const int n0 = h.size();
    const int topBefore = h.top();
    const std::vector<int> got = h.topK(k);
    const std::size_t want = static_cast<std::size_t>(k < n0 ? k : n0);
    return got.size() == want && std::vector<int>(all.begin(), all.begin() + want) == got &&
           h.size() == n0 && h.top() == topBefore && h.isValid();
}

static bool topKAllSizes(const IndexedHeap& h) {
    const int ks[] = {1, 2, 3, 7, 16, 50, 150, 400};
    for (int i = 0; i < 8; ++i) {
        if (!topKMatchesDrain(h, ks[i])) return false;
    }
    return true;
}

// topK sau update, remove, build: thứ tự tính tay rồi so với bản sao drain trên heap lớn.
static void testTopKAfterChanges() {
    IndexedHeap h;
    const int deadlines[] = {5, 3, 8, 1, 9, 7, 2};      // slot 0..6
    for (int i = 0; i < 7; ++i) h.push(i, simple(deadlines[i]));
    CHECK(h.topK(7) == (std::vector<int>{3, 6, 1, 0, 5, 2, 4}));
    CHECK(h.update(4, simple(0)));                      // đi lên tới gốc
    CHECK(h.topK(7) == (std::vector<int>{4, 3, 6, 1, 0, 5, 2}));
    CHECK(h.remove(3));                                 // xóa phần tử đứng thứ hai
    CHECK(h.topK(7) == (std::vector<int>{4, 6, 1, 0, 5, 2}));
    CHECK(h.update(0, simple(100)));                    // đi xuống cuối
    CHECK(h.topK(3) == (std::vector<int>{4, 6, 1}));
    CHECK(h.topK(6) == (std::vector<int>{4, 6, 1, 5, 2, 0}));
    CHECK(h.size() == 6 && h.isValid() && h.top() == 4);

    // Heap lớn: lần lượt build, update, remove, build lại; sau mỗi bước topK phải khớp drain.
    unsigned seed = 2024;
    std::vector<HeapItem> items;
    for (int slot = 0; slot < 300; ++slot) {
        HeapItem item;
        item.slot = slot;
        item.key = randomKey(slot, seed);
        items.push_back(item);
    }
    IndexedHeap big;
    CHECK(big.build(items) && big.size() == 300 && big.isValid());
    CHECK(topKAllSizes(big));

    for (int step = 0; step < 120; ++step) {            // đổi khóa, cả tăng lẫn giảm ưu tiên
        const int slot = (step * 37) % 300;
        CHECK(big.update(slot, randomKey(slot, seed)));
    }
    CHECK(big.size() == 300 && big.isValid());
    CHECK(topKAllSizes(big));

    for (int step = 0; step < 100; ++step) {            // xóa, có cả gốc lẫn giữa heap
        const int slot = step % 2 == 0 ? big.top() : (step * 53) % 300;
        big.remove(slot);                               // slot đã xóa rồi thì false, bỏ qua
    }
    CHECK(big.size() < 300 && big.isValid());
    CHECK(topKAllSizes(big));

    CHECK(big.push(1000, randomKey(5, seed)));          // thêm sau khi xóa, rồi đổi tiếp
    CHECK(big.update(1000, key(3, 0, 0, "AAA")));       // thành đơn đứng đầu
    CHECK(big.topK(1) == (std::vector<int>{1000}));
    CHECK(topKAllSizes(big));

    items.resize(40);                                   // build lại thay toàn bộ
    for (int i = 0; i < 40; ++i) items[i].key = randomKey(items[i].slot, seed);
    CHECK(big.build(items) && big.size() == 40 && big.isValid());
    CHECK(topKAllSizes(big));
    CHECK(big.topK(100).size() == 40);                  // k lớn hơn số đơn

    CHECK(big.build(std::vector<HeapItem>()));
    CHECK(big.topK(5).empty() && big.size() == 0 && big.isValid());
}

int main() {
    testComparator();
    testDecidingCriterion();
    testTopK();
    testTopKAfterChanges();
    testD2Example();
    testEmptyAndInvalid();
    testRemoveMovesUp();
    testRemoveMovesDown();
    testUpdate();
    testBuild();
    return finish("indexed_heap");
}
