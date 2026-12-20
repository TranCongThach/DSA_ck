// Đo MC1, MC2, R2 và bước nạp dữ liệu, so với cách quét tuyến tính.
// Cách chạy: bench.exe <thư mục kết quả> [--ba-moc]. Ghi ket_qua.csv và moi_truong.txt.
//
// Cách đo: mỗi lượt lặp thao tác đến khi đủ ít nhất 100 ms rồi chia trung bình,
// vì một thao tác ngắn hơn nhiều so với độ phân giải đồng hồ.
// - Chạy 5 tiến trình riêng, mỗi tiến trình lấy trung vị của 3 lượt, rồi lấy trung vị
//   của 5 tiến trình. Vị trí dữ liệu trong RAM đổi theo từng lần chạy và có thể làm lệch
//   hơn 20%; lặp lại trong cùng một tiến trình không thấy được độ lệch này.
// - Tra cứu dùng 131.072 truy vấn chọn ngẫu nhiên (hạt giống SEED + 1), gồm khoảng
//   17 nghìn mã khác nhau ở n = 10.000 và 82 nghìn ở n = 100.000. Hủy đơn thì mỗi vòng
//   chọn ngẫu nhiên các mã không trùng nhau. Nếu chỉ lặp vài nghìn mã thì chúng nằm sẵn
//   trong cache và kết quả đẹp hơn thực tế.
// - Lấy đơn ra và hủy đơn làm n giảm dần. Mỗi vòng dựng lại đúng n đơn (không tính
//   giờ) rồi chỉ lấy hoặc hủy nhiều nhất 1% số đơn, nên n thật luôn từ 99% đến 100%.
// - MC2 quét: xáo lại mảng (không tính giờ) trước mỗi lần quét. Nếu quét mãi một mảng
//   thì CPU đoán trước được kết quả các lệnh if khi mảng nhỏ, làm mốc 10.000 nhanh giả.
// - Không gồm việc trừ kho, trả hàng giữ và đổi trạng thái đơn.
#include <algorithm>
#include <cstdio>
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
static const int RUNS = 3;       // số lượt trong một tiến trình
static const int PROCESSES = 5;  // số tiến trình
static const double MIN_RUN_NS = 100e6;
static volatile long long g_sink = 0;  // giữ kết quả để trình biên dịch không bỏ vòng lặp

static std::ofstream g_csv;
static const char* const CSV_HEADER =
    "phep_do,cach_lam,n,ns_trung_vi,ns_nho_nhat,ns_lon_nhat,so_thao_tac_moi_luot\n";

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
    for (int i = 0; i < Q; ++i) {
        const bool miss = rng() % 10 == 0;
        const int number = 1 + static_cast<int>(rng() % static_cast<unsigned>(n)) + (miss ? n : 0);
        productIds.push_back(productCode(number));
        orderIds.push_back(orderCode(number));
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
    const auto shufflePlain = [&]() {
        for (int i = static_cast<int>(plain.items.size()) - 1; i > 0; --i)
            std::swap(plain.items[i], plain.items[rng() % static_cast<unsigned>(i + 1)]);
    };
    measureRounds("MC2 xem don ke tiep", "quet tuyen tinh", n, 1, shufflePlain,
                  [&]() { return plain.findBest(); });

    const int TAKE = n / 100;
    measureRounds("MC2 lay don ke tiep ra", "heap", n, TAKE, [&]() { heap.build(items); }, [&]() {
        const int slot = heap.top();
        heap.remove(slot);
        return slot;
    });
    measureRounds("MC2 lay don ke tiep ra", "quet tuyen tinh", n, 1, [&]() {
        plain.items = items;
        shufflePlain();
    }, [&]() {
        const int at = plain.findBest();
        const int slot = plain.items[at].slot;
        plain.removeAt(at);
        return slot;
    });

    // Hủy khi chỉ biết mã đơn: tìm theo mã rồi gỡ. Các mã trong một vòng không trùng nhau
    // và được chép sẵn ra ngoài giờ đo.
    std::vector<std::string> allIds;
    for (int i = 0; i < n; ++i) allIds.push_back(items[i].key.orderId);
    std::vector<std::string> cancelIds(TAKE);
    int at = 0;
    const auto pickIds = [&]() {
        for (int i = 0; i < TAKE; ++i) {
            std::swap(allIds[i], allIds[i + static_cast<int>(rng() % static_cast<unsigned>(n - i))]);
            cancelIds[i] = allIds[i];
        }
        at = 0;
    };
    measureRounds("R2 huy don theo ma", "bang bam + heap", n, TAKE, [&]() {
        pickIds();
        heap.build(items);
    }, [&]() {
        const int slot = index.find(cancelIds[at++]);
        return heap.remove(slot) ? slot : -1;
    });
    measureRounds("R2 huy don theo ma", "quet tuyen tinh", n, TAKE, [&]() {
        pickIds();
        plain.items = items;
    }, [&]() {
        const int found = plain.findId(cancelIds[at++]);
        plain.removeAt(found);
        return found;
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
    out << "Seed: " << SEED << ", " << PROCESSES << " tien trinh x " << RUNS
        << " luot, moi luot toi thieu 100 ms, lay trung vi\n";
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

// Gộp kết quả các tiến trình: trung vị, nhỏ nhất, lớn nhất của từng dòng.
static bool mergeResults(const std::vector<std::string>& parts, const std::string& path) {
    std::vector<std::string> names, ops;
    std::vector<std::vector<double> > values;
    for (std::size_t p = 0; p < parts.size(); ++p) {
        std::ifstream in(parts[p].c_str());
        std::string line;
        std::getline(in, line);  // dòng tiêu đề
        std::size_t row = 0;
        for (; std::getline(in, line); ++row) {
            std::vector<std::string> cell(1);
            for (std::size_t i = 0; i < line.size(); ++i) {
                if (line[i] == ',') cell.push_back("");
                else cell.back() += line[i];
            }
            if (cell.size() != 7) return false;
            const std::string name = cell[0] + "," + cell[1] + "," + cell[2];
            if (p == 0) {
                names.push_back(name);
                ops.push_back(cell[6]);
                values.push_back(std::vector<double>());
            }
            if (row >= names.size() || names[row] != name) return false;
            values[row].push_back(std::atof(cell[3].c_str()));
        }
        if (row == 0 || row != names.size()) return false;
    }
    std::ofstream out(path.c_str());
    out << CSV_HEADER;
    for (std::size_t r = 0; r < names.size(); ++r) {
        std::sort(values[r].begin(), values[r].end());
        out << names[r] << "," << values[r][values[r].size() / 2] << "," << values[r].front() << ","
            << values[r].back() << "," << ops[r] << "\n";
    }
    return static_cast<bool>(out);
}

// bench <thư mục>            chạy PROCESSES tiến trình con rồi gộp
// bench <thư mục> --ba-moc   như trên nhưng đo thêm n = 1.000, ghi ra hai file *_ba_moc riêng
// bench --mot-lan <file csv> [--ba-moc]  một tiến trình con
int main(int argc, char** argv) {
    if (argc > 2 && std::string(argv[1]) == "--mot-lan") {
        g_csv.open(argv[2]);
        if (!g_csv) return 1;
        g_csv << CSV_HEADER;
#ifdef _WIN32
        if (!pinToOneCpu()) return 1;
#endif
        if (argc > 3 && std::string(argv[3]) == "--ba-moc") benchSize(1000);
        benchSize(10000);
        benchSize(100000);
        return 0;
    }

    const std::string dir = argc > 1 ? argv[1] : "bench/results";
    const bool threeSizes = argc > 2 && std::string(argv[2]) == "--ba-moc";
    const std::string suffix = threeSizes ? "_ba_moc" : "";
    bool pinned = false;
#ifdef _WIN32
    pinned = true;  // tiến trình con báo lỗi nếu không ghim được
#endif
    std::vector<std::string> parts;
    bool ok = true;
    for (int p = 1; ok && p <= PROCESSES; ++p) {
        std::cout << "--- Tien trinh " << p << "/" << PROCESSES << std::endl;
        parts.push_back(dir + "/tam_" + std::to_string(p) + ".csv");
        std::string command = "\"" + std::string(argv[0]) + "\" --mot-lan \"" + parts.back() + "\"";
        if (threeSizes) command += " --ba-moc";
#ifdef _WIN32
        command = "\"" + command + "\"";  // cmd bỏ cặp nháy ngoài cùng
#endif
        ok = std::system(command.c_str()) == 0;
    }
    ok = ok && mergeResults(parts, dir + "/ket_qua" + suffix + ".csv");
    for (std::size_t p = 0; p < parts.size(); ++p) std::remove(parts[p].c_str());
    if (!ok) {
        std::cerr << "Do khong thanh cong, file ket qua khong duoc cap nhat\n";
        return 1;
    }
    writeEnvironment(dir + "/moi_truong" + suffix + ".txt", pinned);
    return 0;
}
