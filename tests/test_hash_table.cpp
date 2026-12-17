#include <string>
#include "../src/core/hash_table.h"
#include "check.h"

// Hàm băm cố ý dở: mọi khóa rơi vào cùng một ô.
static unsigned badHash(const std::string&) { return 7; }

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
        CHECK(t.longestChain() == 5);
    }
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

int main() {
    testInsertFind();
    testDuplicate();
    testRehash();
    testRealCodes();
    testCollisions();
    testSwap();
    return finish("hash_table");
}
