// So Engine với một mô hình đơn giản (chỉ quét tuyến tính) qua hàng chục nghìn
// thao tác ngẫu nhiên. Hai bên phải cho kết quả giống nhau sau từng thao tác.
#include <algorithm>
#include <random>
#include <string>
#include <vector>
#include "../src/core/engine.h"
#include "check.h"

static const Time NOW = 202612171000LL;

struct NaiveOrder {
    std::string id;
    std::vector<OrderLine> lines;
    Time placedAt, deadline;
    int urgency;
    OrderState state;
};

// Viết tách hẳn khỏi src/core để không lặp lại cùng một lỗi.
struct Model {
    std::vector<long long> onHand, reserved;
    std::vector<NaiveOrder> orders;
    std::vector<int> recent;
    std::size_t limit;

    bool enough(const NaiveOrder& o) const {
        for (const OrderLine& l : o.lines)
            if (onHand[std::stoi(l.productId)] - reserved[std::stoi(l.productId)] < l.quantity) return false;
        return true;
    }
    void hold(const NaiveOrder& o, int sign) {
        for (const OrderLine& l : o.lines) reserved[std::stoi(l.productId)] += sign * l.quantity;
    }
    void moved(int p) {
        recent.erase(std::remove(recent.begin(), recent.end(), p), recent.end());
        recent.insert(recent.begin(), p);
        if (recent.size() > limit) recent.resize(limit);
    }
    int next() const {
        int best = -1;
        for (std::size_t i = 0; i < orders.size(); ++i) {
            if (orders[i].state != OrderState::Pending) continue;
            if (best == -1) { best = static_cast<int>(i); continue; }
            const NaiveOrder& a = orders[i];
            const NaiveOrder& b = orders[best];
            const bool first = a.urgency != b.urgency     ? a.urgency > b.urgency
                               : a.deadline != b.deadline ? a.deadline < b.deadline
                               : a.placedAt != b.placedAt ? a.placedAt < b.placedAt
                                                          : a.id < b.id;
            if (first) best = static_cast<int>(i);
        }
        return best;
    }
};

static bool same(const Engine& e, const Model& m) {
    for (std::size_t p = 0; p < m.onHand.size(); ++p) {
        const Product* q = e.findProduct(std::to_string(p));
        if (q->onHand != m.onHand[p] || q->reserved != m.reserved[p]) return false;
    }
    const int n = m.next();
    const Order* top = e.nextOrder();
    if ((top == nullptr) != (n == -1)) return false;
    if (top != nullptr && top->id != m.orders[n].id) return false;
    const std::vector<const Product*> r = e.recentProducts();
    if (r.size() != m.recent.size()) return false;
    for (std::size_t i = 0; i < r.size(); ++i)
        if (r[i]->id != std::to_string(m.recent[i])) return false;
    return true;
}

static void run(unsigned seed, int steps) {
    std::mt19937 rng(seed);
    const int products = 8;
    Engine first, second;
    Engine* e = &first;
    Engine* spare = &second;
    Model m;
    m.onHand.assign(products, 0);
    m.reserved.assign(products, 0);
    m.limit = 4;
    for (int p = 0; p < products; ++p) e->addProduct(std::to_string(p), "x");
    e->setRecentLimit(4);

    for (int step = 0; step < steps; ++step) {
        const int action = rng() % 100;
        const int pick = m.orders.empty() ? -1 : static_cast<int>(rng() % m.orders.size());
        if (action < 30) {
            NaiveOrder o;
            o.id = "D" + std::to_string(rng() % 1000000);
            bool taken = false;
            for (const NaiveOrder& x : m.orders) taken = taken || x.id == o.id;
            const int count = 1 + rng() % 3;
            const int start = rng() % products;
            for (int i = 0; i < count; ++i) {
                OrderLine l;
                l.productId = std::to_string((start + i) % products);
                l.quantity = 1 + rng() % 4;
                o.lines.push_back(l);
            }
            o.placedAt = 202612170800LL + rng() % 3;   // khoảng hẹp để có nhiều ca bằng nhau
            o.deadline = 202612180800LL + rng() % 4;
            o.urgency = 1 + rng() % 3;
            const Status s = e->placeOrder(o.id, o.lines, o.placedAt, o.deadline, o.urgency);
            CHECK(s == (taken ? Status::Duplicate : Status::Ok));
            if (!taken) {
                o.state = m.enough(o) ? OrderState::Pending : OrderState::WaitingStock;
                if (o.state == OrderState::Pending) m.hold(o, 1);
                m.orders.push_back(o);
            }
        } else if (action < 45) {
            const int p = rng() % products;
            const long long q = 1 + rng() % 8;
            CHECK(e->restock(std::to_string(p), q, NOW) == Status::Ok);
            m.onHand[p] += q;
            m.moved(p);
        } else if (action < 60 && pick >= 0) {
            NaiveOrder& o = m.orders[pick];
            const bool ok = o.state == OrderState::Pending || o.state == OrderState::WaitingStock;
            CHECK(e->cancelOrder(o.id) == (ok ? Status::Ok : Status::NotAllowed));
            if (o.state == OrderState::Pending) m.hold(o, -1);
            if (ok) o.state = OrderState::Cancelled;
        } else if (action < 75 && pick >= 0) {
            NaiveOrder& o = m.orders[pick];
            const int u = 1 + rng() % 3;
            const bool ok = o.state == OrderState::Pending;
            CHECK(e->changeUrgency(o.id, u) == (ok ? Status::Ok : Status::NotAllowed));
            if (ok) o.urgency = u;
        } else if (action < 88 && pick >= 0) {
            const int n = m.next();
            NaiveOrder& o = m.orders[n >= 0 && rng() % 2 ? n : pick];
            const bool ok = o.state == OrderState::Pending;
            CHECK(e->shipOrder(o.id, NOW) == (ok ? Status::Ok : Status::NotAllowed));
            if (ok) {
                m.hold(o, -1);
                for (const OrderLine& l : o.lines) {
                    m.onHand[std::stoi(l.productId)] -= l.quantity;
                    m.moved(std::stoi(l.productId));
                }
                o.state = OrderState::Completed;
            }
        } else if (action < 96 && pick >= 0) {
            NaiveOrder& o = m.orders[pick];
            const bool ok = o.state == OrderState::WaitingStock && m.enough(o);
            CHECK(e->retryOrder(o.id) == (ok ? Status::Ok : Status::NotAllowed));
            if (ok) {
                m.hold(o, 1);
                o.state = OrderState::Pending;
            }
        } else if (action < 98) {
            m.limit = 1 + rng() % 6;
            CHECK(e->setRecentLimit(static_cast<long long>(m.limit)) == Status::Ok);
            if (m.recent.size() > m.limit) m.recent.resize(m.limit);
        } else {                                        // lưu, nạp sang engine khác rồi chạy tiếp
            std::string error;
            CHECK(spare->importState(e->exportState(), error));
            std::swap(e, spare);
        }
        const bool equal = same(*e, m);
        CHECK(equal);
        if (!equal) {
            std::cout << "  seed " << seed << ", buoc " << step << ", thao tac " << action << "\n";
            return;
        }
    }
}

int main() {
    for (unsigned seed = 1; seed <= 20; ++seed) run(seed, 1500);
    return finish("random vs model");
}
