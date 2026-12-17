#include "data_gen.h"

#include <algorithm>
#include <random>
#include <utility>

namespace {

int nextInt(std::mt19937& rng, int lo, int hi) {
    unsigned span = static_cast<unsigned>(hi - lo + 1);
    return lo + static_cast<int>(rng() % span);
}

std::string formatCode(const char* prefix, int number) {
    std::string code(prefix);
    std::string digits = std::to_string(number);
    if (digits.size() < 7) {
        code.append(7 - digits.size(), '0');
    }
    code += digits;
    return code;
}

template <typename T>
void fisherYates(std::vector<T>& items, std::mt19937& rng) {
    for (int i = static_cast<int>(items.size()) - 1; i > 0; --i) {
        int j = static_cast<int>(rng() % static_cast<unsigned>(i + 1));
        std::swap(items[i], items[j]);
    }
}

Time makeTime(int day, int hour, int minute) {
    return 202612000000LL
         + static_cast<Time>(day) * 10000LL
         + static_cast<Time>(hour) * 100LL
         + static_cast<Time>(minute);
}

// Lấy từng số một: C++ không quy định thứ tự tính tham số của hàm, nên gọi
// makeTime(nextInt(), nextInt(), nextInt()) có thể ra khác nhau giữa các máy.
Time randomTime(std::mt19937& rng, int firstDay, int lastDay) {
    const int day = nextInt(rng, firstDay, lastDay);
    const int hour = nextInt(rng, 0, 23);
    const int minute = nextInt(rng, 0, 59);
    return makeTime(day, hour, minute);
}

}  // namespace

std::string productCode(int number) {
    return formatCode("SP", number);
}

std::string orderCode(int number) {
    return formatCode("DH", number);
}

SystemState makeState(int productCount, int orderCount, unsigned seed) {
    SystemState state;
    if (productCount <= 0) {
        return state;
    }

    static const char* kCategories[] = {
        "Ao", "Quan", "Giay", "Tui", "Mu", "Vay", "Kinh", "Dong ho"
    };
    const int categoryCount = static_cast<int>(sizeof(kCategories) / sizeof(kCategories[0]));

    std::mt19937 rng(seed);

    state.products.reserve(static_cast<size_t>(productCount));
    for (int i = 1; i <= productCount; ++i) {
        Product p;
        p.id = productCode(i);
        p.name = std::string(kCategories[(i - 1) % categoryCount]) + " " + std::to_string(i);
        p.onHand = 0;
        p.reserved = 0;
        p.lastChange = 0;
        state.products.push_back(p);
    }

    if (orderCount > 0) {
        state.orders.reserve(static_cast<size_t>(orderCount));
        state.items.reserve(static_cast<size_t>(orderCount) * 2);

        int maxLines = std::min(3, productCount);
        for (int i = 1; i <= orderCount; ++i) {
            Order o;
            o.id = orderCode(i);
            o.placedAt = randomTime(rng, 1, 15);
            o.deadline = randomTime(rng, 16, 31);
            o.urgency = nextInt(rng, MIN_URGENCY, MAX_URGENCY);
            o.state = OrderState::Pending;
            state.orders.push_back(o);

            int lineCount = nextInt(rng, 1, maxLines);
            int picked[3] = {-1, -1, -1};
            for (int k = 0; k < lineCount; ++k) {
                int idx = nextInt(rng, 0, productCount - 1);
                // Chọn lại nếu trùng sản phẩm đã có trong đơn (tối đa 3 dòng).
                while ((k >= 1 && idx == picked[0]) || (k >= 2 && idx == picked[1])) {
                    idx = nextInt(rng, 0, productCount - 1);
                }
                picked[k] = idx;

                long long qty = nextInt(rng, 1, 5);
                state.items.push_back({o.id, state.products[idx].id, qty});
                state.products[idx].reserved += qty;
            }
        }
    }

    // Tính onHand sau khi đã cộng dồn toàn bộ reserved từ các đơn.
    for (size_t i = 0; i < state.products.size(); ++i) {
        state.products[i].onHand = state.products[i].reserved + nextInt(rng, 0, 200);
    }

    fisherYates(state.products, rng);
    fisherYates(state.orders, rng);

    return state;
}
