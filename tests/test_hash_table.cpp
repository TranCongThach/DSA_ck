#include <climits>
#include <string>
#include "../src/core/hash_table.h"
#include "check.h"

// Hàm băm cố ý dở: mọi khóa rơi vào cùng một ô.
static unsigned badHash(const std::string&) { return 7; }

// Hàm băm thứ hai (djb2) để thử swap giữa hai bảng dùng hai hàm băm khác nhau.
static unsigned djb2(const std::string& key) {
    unsigned h = 5381u;
    for (std::size_t i = 0; i < key.size(); ++i) h = h * 33u + static_cast<unsigned char>(key[i]);
    return h;
}

static std::string code(int i) { return "SP" + std::to_string(i); }

static void testInsertFind() {
    HashTable t;
    CHECK(t.size() == 0);
    CHECK(t.find("SP001") == -1);          // E01: bảng rỗng
    CHECK(t.insert("SP001", 0));
    CHECK(t.insert("SP002", 1));
    CHECK(t.find("SP001") == 0);
    CHECK(t.find("SP002") == 1);
    CHECK(t.find("SP003") == -1);          // E01: không có mã
    CHECK(t.find("") == -1);
    CHECK(t.find("sp001") == -1);          // phân biệt hoa thường
}

static void testDuplicate() {
    HashTable t;
    CHECK(t.insert("DH1", 5));
    CHECK(!t.insert("DH1", 9));            // E14
    CHECK(t.find("DH1") == 5);             // giá trị cũ giữ nguyên
    CHECK(t.size() == 1);
}

// Chèn trùng đúng lúc bảng sắp phải băm lại (12 khóa / 16 ô): không được mở rộng bảng.
static void testDuplicateAtLoadLimit() {
    HashTable t;
    for (int i = 0; i < 12; ++i) CHECK(t.insert(code(i), i));
    CHECK(t.size() == 12 && t.bucketCount() == 16);
    CHECK(!t.insert(code(5), 99));
    CHECK(t.bucketCount() == 16);          // trùng thì không băm lại
    CHECK(t.size() == 12 && t.find(code(5)) == 5);
    CHECK(t.insert(code(12), 12));         // khóa mới thứ 13 mới làm bảng mở rộng
    CHECK(t.bucketCount() == 32);
}

static void testEmptyKeyAndNegativeSlot() {
    HashTable t;
    CHECK(t.insert("", 3));
    CHECK(t.find("") == 3);
    CHECK(!t.insert("", 4));
    CHECK(!t.insert("A", -1));             // -1 trùng giá trị "không tìm thấy"
    CHECK(!t.insert("A", -5));
    CHECK(t.find("A") == -1);
    CHECK(t.size() == 1);
    CHECK(t.insert("A", 0));               // slot 0 hợp lệ
    CHECK(t.find("A") == 0);
}

static void testRehash() {
    HashTable t;
    const int before = t.bucketCount();
    const int n = 20000;
    bool loadOk = true;                    // hệ số tải không vượt 0,75 ở mọi thời điểm
    for (int i = 0; i < n; ++i) {
        CHECK(t.insert(code(i), i));
        loadOk = loadOk && t.size() * 4 <= t.bucketCount() * 3;
    }
    CHECK(loadOk);
    CHECK(t.size() == n);
    CHECK(t.bucketCount() > before);
    bool allFound = true;
    for (int i = 0; i < n; ++i) allFound = allFound && t.find(code(i)) == i;
    CHECK(allFound);
    CHECK(t.find(code(n)) == -1);
    CHECK(t.longestChain() < 15);          // khóa phân bố đều
}

// Mã của hệ thống chỉ khác nhau vài chữ số cuối, vẫn phải rải đều. D3 dẫn con số này.
static void testRealCodes() {
    const char* prefixes[] = {"SP", "DH"};
    for (int p = 0; p < 2; ++p) {
        HashTable t;
        for (int i = 1; i <= 100000; ++i) {
            const std::string digits = std::to_string(i);
            t.insert(prefixes[p] + std::string(7 - digits.size(), '0') + digits, i);
        }
        CHECK(t.size() == 100000);
        CHECK(t.bucketCount() == 262144);  // hệ số tải 0,38, D3 dẫn số này
        CHECK(t.longestChain() == 5);
    }
    HashTable small;  // mốc 10.000: 16.384 ô, hệ số tải 0,61
    for (int i = 1; i <= 10000; ++i) small.insert("SP" + std::to_string(1000000 + i), i);
    CHECK(small.bucketCount() == 16384);
}

static void testCollisions() {
    HashTable t(badHash);
    for (int i = 0; i < 200; ++i) CHECK(t.insert(code(i), i));
    CHECK(t.longestChain() == 200);        // trường hợp xấu nhất O(n)
    bool allFound = true;
    for (int i = 0; i < 200; ++i) allFound = allFound && t.find(code(i)) == i;
    CHECK(allFound);                       // chậm nhưng vẫn đúng
    CHECK(!t.insert(code(50), 1));
    CHECK(t.find("khong-co") == -1);
}

static void testSwap() {
    HashTable a, b;
    a.insert("A", 1);
    b.insert("B", 2);
    b.insert("C", 3);
    a.swap(b);
    CHECK(a.size() == 2 && a.find("B") == 2 && a.find("A") == -1);
    CHECK(b.size() == 1 && b.find("A") == 1);
}

// Hai bảng dùng hai hàm băm khác nhau: swap phải đổi cả hàm băm đi kèm.
static void testSwapDifferentHash() {
    HashTable a(fnv1a), b(djb2);
    for (int i = 0; i < 10; ++i) CHECK(a.insert(code(i), i));
    for (int i = 0; i < 5; ++i) CHECK(b.insert("DH" + std::to_string(i), 100 + i));
    a.swap(b);
    bool ok = true;
    for (int i = 0; i < 10; ++i) ok = ok && b.find(code(i)) == i;
    for (int i = 0; i < 5; ++i) ok = ok && a.find("DH" + std::to_string(i)) == 100 + i;
    CHECK(ok);
    CHECK(a.size() == 5 && b.size() == 10);
    // Chèn thêm sau swap, đủ nhiều để băm lại, rồi tìm lại mọi khóa.
    for (int i = 10; i < 200; ++i) CHECK(b.insert(code(i), i));
    for (int i = 5; i < 100; ++i) CHECK(a.insert("DH" + std::to_string(i), 100 + i));
    ok = true;
    for (int i = 0; i < 200; ++i) ok = ok && b.find(code(i)) == i;
    for (int i = 0; i < 100; ++i) ok = ok && a.find("DH" + std::to_string(i)) == 100 + i;
    CHECK(ok);
    CHECK(a.find("SP1") == -1 && b.find("DH1") == -1);
}

// So với giá trị chuẩn đã công bố của FNV-1a 32 bit. Các test khác vẫn qua nếu hàm băm
// bị sửa sai mà vẫn rải đều, nên phải kiểm trực tiếp.
static void testFnv1aKnownValues() {
    CHECK(fnv1a("") == 0x811c9dc5u);
    CHECK(fnv1a("a") == 0xe40c292cu);
    CHECK(fnv1a("foobar") == 0xbf9cf968u);
    // Byte 0xFF phải được hiểu là 255, không phải -1.
    const char highByte[] = {'A', '\xFF', 'B'};
    CHECK(fnv1a(std::string(highByte, 3)) == 0x5ca1e751u);
}

// std::string được phép chứa byte 0: băm và so sánh phải xét cả phần đứng sau nó.
static void testKeyWithZeroByte() {
    const char raw[] = {'A', '\0', 'B'};
    const std::string key(raw, 3);
    CHECK(fnv1a(key) == 0x941dd992u);
    HashTable t;
    CHECK(t.insert("A", 1));
    CHECK(t.insert(key, 2));
    CHECK(t.find("A") == 1);
    CHECK(t.find(key) == 2);
}

static void testMaxSlot() {
    HashTable t;
    CHECK(t.insert("SP001", INT_MAX));
    CHECK(t.find("SP001") == INT_MAX);
}

int main() {
    testInsertFind();
    testDuplicate();
    testDuplicateAtLoadLimit();
    testEmptyKeyAndNegativeSlot();
    testRehash();
    testRealCodes();
    testCollisions();
    testSwap();
    testSwapDifferentHash();
    testFnv1aKnownValues();
    testKeyWithZeroByte();
    testMaxSlot();
    return finish("hash_table");
}
