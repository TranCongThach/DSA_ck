// So ô đông nhất của FNV-1a với mức của một hàm băm ngẫu nhiên lý tưởng.
// D3 (ô biện minh MC1) dẫn kết quả của chương trình này.
// Biên dịch: g++ -std=c++14 -O2 bench\mo_phong_o_dong_nhat.cpp -o build\mo_phong.exe
//
// Rải 100.000 mã vào 262.144 ô (đúng số ô bảng băm có ở 100.000 mã),
// lặp 200 lần với hạt giống cố định, đếm xem ô đông nhất có bao nhiêu mã.
#include "../src/core/hash_table.h"

#include <algorithm>
#include <iostream>
#include <map>
#include <random>
#include <string>
#include <vector>

int main() {
    const int N = 100000, BUCKETS = 262144, RUNS = 200;
    std::mt19937 rng(1);
    std::map<int, int> lan;  // ô đông nhất -> số lần gặp
    std::vector<int> dem(BUCKETS);
    for (int r = 0; r < RUNS; ++r) {
        std::fill(dem.begin(), dem.end(), 0);
        int lonNhat = 0;
        for (int i = 0; i < N; ++i) {
            const int c = ++dem[rng() % BUCKETS];
            if (c > lonNhat) lonNhat = c;
        }
        ++lan[lonNhat];
    }
    std::cout << "Ngau nhien, " << RUNS << " lan:";
    for (auto& x : lan) std::cout << "  " << x.first << " ma: " << x.second << " lan";
    std::cout << "\n";

    const char* dau[] = {"SP", "DH"};
    for (int p = 0; p < 2; ++p) {
        HashTable t;
        for (int i = 1; i <= N; ++i) {
            const std::string so = std::to_string(i);
            t.insert(dau[p] + std::string(7 - so.size(), '0') + so, i);
        }
        std::cout << "FNV-1a, ma " << dau[p] << ": " << t.bucketCount() << " o, o dong nhat "
                  << t.longestChain() << " ma\n";
    }
    return 0;
}
