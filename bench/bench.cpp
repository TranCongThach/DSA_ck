// Đo MC1, MC2, R2 và bước nạp dữ liệu, so với cách quét tuyến tính.
// Cách chạy: bench.exe <thư mục kết quả>. Ghi ket_qua.csv và moi_truong.txt.
//
// Cách đo: mỗi lượt lặp thao tác đến khi đủ ít nhất 100 ms rồi chia trung bình,
// vì một thao tác ngắn hơn nhiều so với độ phân giải đồng hồ. Mỗi phép đo chạy
// 5 lượt, lấy trung vị.
// - Tra cứu và hủy dùng hơn 130.000 truy vấn khác nhau. Nếu chỉ lặp vài nghìn mã
//   thì chúng nằm sẵn trong cache và kết quả đẹp hơn thực tế.
// - MC2: mỗi vòng dựng lại đúng n đơn (không tính giờ) rồi mới tính giờ lấy ra
//   1.000 đơn liên tiếp, nên hai cách luôn làm trên cùng một tập đơn.
// - R2: hủy xong đưa lại đúng đơn đó để số đơn chờ luôn bằng n.
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <vector>
#include "../src/core/engine.h"
#include "data_gen.h"

#ifdef _WIN32
#include <windows.h>
static double nowNs() {
    LARGE_INTEGER t, f;
    QueryPerformanceCounter(&t);
    QueryPerformanceFrequency(&f);
    return static_cast<double>(t.QuadPart) * 1e9 / static_cast<double>(f.QuadPart);
}
// CPU lai có nhân nhanh và nhân chậm. Để Windows tự chọn thì cùng một phép đo có thể
// lệch khoảng 2 lần giữa hai lượt, nên ghim vào một nhân cố định (nhân logic số 2).
static const int PINNED_CPU = 2;
static bool pinToOneCpu() {
    SetPriorityClass(GetCurrentProcess(), HIGH_PRIORITY_CLASS);
    return SetThreadAffinityMask(GetCurrentThread(), static_cast<DWORD_PTR>(1) << PINNED_CPU) != 0;
}
#else
#include <chrono>
static double nowNs() {
    return std::chrono::duration<double, std::nano>(
               std::chrono::steady_clock::now().time_since_epoch()).count();
}
#endif

static const unsigned SEED = 20261217u;
static const int RUNS = 5;
static const double MIN_RUN_NS = 100e6;
static volatile long long g_sink = 0;  // giữ kết quả để trình biên dịch không bỏ vòng lặp

static std::ofstream g_csv;

static void report(const std::string& name, const std::string& method, int n,
                   std::vector<double> perOp, long long ops) {
    std::sort(perOp.begin(), perOp.end());
    const double median = perOp[perOp.size() / 2];
    g_csv << name << "," << method << "," << n << "," << median << "," << perOp.front() << ","
          << perOp.back() << "," << ops << "\n";
    std::cout << name << " | " << method << " | n=" << n << " | " << median << " ns/thao tac\n";
}

// op(i) thực hiện thao tác thứ i và trả về một số bất kỳ phụ thuộc kết quả.
template <class Op>
static void measure(const std::string& name, const std::string& method, int n, Op op) {
    long long ops = 1;
    long long next = 0;
    std::vector<double> perOp;
    while (static_cast<int>(perOp.size()) < RUNS) {
        long long sum = 0;
        const double start = nowNs();
        for (long long i = 0; i < ops; ++i) sum += op(next + i);
        const double elapsed = nowNs() - start;
        g_sink += sum;
        next += ops;
        if (elapsed < MIN_RUN_NS) {  // lượt quá ngắn: bỏ, tăng số thao tác, đo lại từ đầu
            ops *= 2;
            perOp.clear();
        } else {
            perOp.push_back(elapsed / static_cast<double>(ops));
        }
    }
    report(name, method, n, perOp, ops);
}

// Như measure, nhưng trước mỗi vòng gọi setup() mà không tính giờ,
// rồi tính giờ cho k thao tác liên tiếp.
template <class Setup, class Op>
static void measureRounds(const std::string& name, const std::string& method, int n, int k,
                          Setup setup, Op op) {
    std::vector<double> perOp;
    long long ops = 0;
    for (int run = 0; run < RUNS; ++run) {
        double elapsed = 0;
        long long sum = 0;
        ops = 0;
        while (elapsed < MIN_RUN_NS) {
            setup();
            const double start = nowNs();
            for (int i = 0; i < k; ++i) sum += op();
            elapsed += nowNs() - start;
            ops += k;
        }
        g_sink += sum;
        perOp.push_back(elapsed / static_cast<double>(ops));
    }
    report(name, method, n, perOp, ops);
}

static PriorityKey keyOf(const Order& o) {
    PriorityKey k;
    k.urgency = o.urgency;
    k.deadline = o.deadline;
    k.placedAt = o.placedAt;
    k.orderId = o.id;
    return k;
}

// Cách làm không có cấu trúc: đơn chờ nằm trong mảng không sắp xếp.
struct PlainArray {
    std::vector<HeapItem> items;

    int findBest() const {
        int best = 0;
        for (int i = 1; i < static_cast<int>(items.size()); ++i) {
            if (before(items[i].key, items[best].key)) best = i;
        }
        return best;
    }
    int findId(const std::string& id) const {
        for (int i = 0; i < static_cast<int>(items.size()); ++i) {
            if (items[i].key.orderId == id) return i;
        }
        return -1;
    }
    void removeAt(int i) {
        std::swap(items[i], items.back());
        items.pop_back();
    }
};

static void benchSize(int n) {
    const SystemState state = makeState(n, n, SEED);
    Engine engine;
    std::string error;
    if (!engine.importState(state, error) || engine.pendingCount() != n) {
        std::cerr << "Du lieu sinh ra khong hop le: " << error << "\n";
        std::exit(1);
    }

    // Truy vấn chuẩn bị sẵn: 90% mã có thật, 10% mã không tồn tại.
    std::mt19937 rng(SEED + 1);
    const int Q = 1 << 17;
    std::vector<std::string> productIds, orderIds;
    std::vector<int> picks;
    for (int i = 0; i < Q; ++i) {
        const bool miss = rng() % 10 == 0;
        const int number = 1 + static_cast<int>(rng() % static_cast<unsigned>(n)) + (miss ? n : 0);
        productIds.push_back(productCode(number));
        orderIds.push_back(orderCode(number));
        picks.push_back(static_cast<int>(rng() % static_cast<unsigned>(n)));
    }

    measure("MC1 tra san pham", "bang bam", n, [&](long long i) {
        return engine.findProduct(productIds[i % Q]) != nullptr ? 1 : 0;
    });
    measure("MC1 tra san pham", "quet tuyen tinh", n, [&](long long i) {
        const std::string& id = productIds[i % Q];
        for (std::size_t k = 0; k < state.products.size(); ++k)
            if (state.products[k].id == id) return 1;
        return 0;
    });
    measure("MC1 tra don hang", "bang bam", n, [&](long long i) {
        return engine.findOrder(orderIds[i % Q]) != nullptr ? 1 : 0;
    });
    measure("MC1 tra don hang", "quet tuyen tinh", n, [&](long long i) {
        const std::string& id = orderIds[i % Q];
        for (std::size_t k = 0; k < state.orders.size(); ++k)
            if (state.orders[k].id == id) return 1;
        return 0;
    });

    std::vector<HeapItem> items;
    HashTable index;
    for (int i = 0; i < n; ++i) {
        HeapItem item;
        item.slot = i;
        item.key = keyOf(state.orders[i]);
        items.push_back(item);
        index.insert(state.orders[i].id, i);
    }
    IndexedHeap heap;
    heap.build(items);
    PlainArray plain;
    plain.items = items;

    measure("MC2 xem don ke tiep", "heap", n, [&](long long) { return engine.nextOrder()->urgency; });
    measure("MC2 xem don ke tiep", "quet tuyen tinh", n, [&](long long) { return plain.findBest(); });

    const int TAKE = 1000;
    measureRounds("MC2 lay don ke tiep ra", "heap", n, TAKE, [&]() { heap.build(items); }, [&]() {
        const int slot = heap.top();
        heap.remove(slot);
        return slot;
    });
    measureRounds("MC2 lay don ke tiep ra", "quet tuyen tinh", n, TAKE,
                  [&]() { plain.items = items; }, [&]() {
        const int at = plain.findBest();
        const int slot = plain.items[at].slot;
        plain.removeAt(at);
        return slot;
    });

    heap.build(items);
    plain.items = items;
    // Chỉ biết mã đơn: tìm, gỡ ra, rồi đưa lại để n không đổi.
    measure("R2 huy don theo ma va them lai", "bang bam + heap", n, [&](long long i) {
        const PriorityKey& key = items[picks[i % Q]].key;
        const int slot = index.find(key.orderId);
        heap.remove(slot);
        heap.push(slot, key);
        return slot;
    });
    measure("R2 huy don theo ma va them lai", "quet tuyen tinh", n, [&](long long i) {
        const HeapItem& item = items[picks[i % Q]];
        plain.removeAt(plain.findId(item.key.orderId));
        plain.items.push_back(item);
        return item.slot;
    });

    // Một thao tác ở đây là nạp cả bộ dữ liệu: kiểm tra, dựng hai bảng băm và heap.
    measure("Nap du lieu vao bo nho", "importState", n, [&](long long) {
        Engine e;
        std::string message;
        return e.importState(state, message) ? 1 : 0;
    });
}

static void writeEnvironment(const std::string& path, bool pinned) {
    (void)pinned;
    std::ofstream out(path.c_str());
    const std::time_t t = std::time(nullptr);
    char when[32];
    std::strftime(when, sizeof when, "%Y-%m-%d %H:%M", std::localtime(&t));
    out << "Thoi diem do: " << when << "\n";
    out << "Trinh bien dich: g++ " << __VERSION__ << ", " << sizeof(void*) * 8 << " bit\n";
#ifdef BENCH_COMMAND
    out << "Lenh bien dich: " << BENCH_COMMAND << "\n";
#endif
    out << "Seed: " << SEED << ", so luot: " << RUNS << ", moi luot toi thieu 100 ms, lay trung vi\n";
#ifdef _WIN32
    char cpu[128] = "khong ro";
    DWORD size = sizeof cpu;
    HKEY key;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", 0,
                      KEY_READ, &key) == ERROR_SUCCESS) {
        RegQueryValueExA(key, "ProcessorNameString", nullptr, nullptr,
                         reinterpret_cast<LPBYTE>(cpu), &size);
        RegCloseKey(key);
    }
    out << "CPU: " << cpu << "\n";
    out << "Ghim vao nhan logic so " << PINNED_CPU << ": " << (pinned ? "co" : "khong duoc") << "\n";
    MEMORYSTATUSEX memory;
    memory.dwLength = sizeof memory;
    if (GlobalMemoryStatusEx(&memory)) {
        out << "RAM: " << memory.ullTotalPhys / (1024 * 1024) << " MB\n";
    }
#endif
}

int main(int argc, char** argv) {
    const std::string dir = argc > 1 ? argv[1] : "bench/results";
    g_csv.open((dir + "/ket_qua.csv").c_str());
    if (!g_csv) {
        std::cerr << "Khong ghi duoc vao " << dir << "\n";
        return 1;
    }
    g_csv << "phep_do,cach_lam,n,ns_trung_vi,ns_nho_nhat,ns_lon_nhat,so_thao_tac_moi_luot\n";
    bool pinned = false;
#ifdef _WIN32
    pinned = pinToOneCpu();
#endif
    writeEnvironment(dir + "/moi_truong.txt", pinned);
    benchSize(10000);
    benchSize(100000);
    return 0;
}
