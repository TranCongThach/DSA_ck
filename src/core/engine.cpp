#include "engine.h"

#include <utility>

bool isValidTime(Time t) {
    if (t < 100001010000LL || t > 999912312359LL) return false;
    const int minute = static_cast<int>(t % 100);
    const int hour = static_cast<int>(t / 100 % 100);
    const int day = static_cast<int>(t / 10000 % 100);
    const int month = static_cast<int>(t / 1000000 % 100);
    const int year = static_cast<int>(t / 100000000);
    if (minute > 59 || hour > 23 || month < 1 || month > 12) return false;
    static const int DAYS[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int days = DAYS[month - 1];
    const bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    if (month == 2 && leap) days = 29;
    return day >= 1 && day <= days;
}

// Mã và tên phải ghi được vào CSV: không rỗng, không dấu phẩy, không ký tự
// điều khiển, không có khoảng trắng ở hai đầu.
static bool isCleanText(const std::string& text) {
    if (text.empty() || text[0] == ' ' || text[text.size() - 1] == ' ') return false;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(text[i]);
        if (c < 32 || c == 127 || c == ',') return false;
    }
    return true;
}

static bool isValidQuantity(long long quantity) { return quantity >= 1 && quantity <= MAX_QUANTITY; }

static bool isValidUrgency(int urgency) { return urgency >= MIN_URGENCY && urgency <= MAX_URGENCY; }

static PriorityKey keyOf(const Order& order) {
    PriorityKey key;
    key.urgency = order.urgency;
    key.deadline = order.deadline;
    key.placedAt = order.placedAt;
    key.orderId = order.id;
    return key;
}

// ---------- Kho ----------

Status Engine::addProduct(const std::string& id, const std::string& name) {
    if (!isCleanText(id) || !isCleanText(name)) return Status::InvalidInput;
    if (!productIndex_.insert(id, productCount())) return Status::Duplicate;
    Product p;
    p.id = id;
    p.name = name;
    p.onHand = 0;
    p.reserved = 0;
    p.lastChange = 0;
    products_.push_back(p);
    return Status::Ok;
}

Status Engine::restock(const std::string& productId, long long quantity, Time now) {
    if (!isValidQuantity(quantity) || !isValidTime(now)) return Status::InvalidInput;
    const int slot = productIndex_.find(productId);
    if (slot == -1) return Status::NotFound;
    Product& p = products_[slot];
    if (p.onHand + quantity > MAX_STOCK) return Status::InvalidInput;
    p.onHand += quantity;
    p.lastChange = now;
    recent_.touch(slot);
    return Status::Ok;
}

// ---------- MC1 ----------

const Product* Engine::findProduct(const std::string& id) const {
    const int slot = productIndex_.find(id);
    return slot == -1 ? nullptr : &products_[slot];
}

const Order* Engine::findOrder(const std::string& id) const {
    const int slot = orderIndex_.find(id);
    return slot == -1 ? nullptr : &orders_[slot];
}

// ---------- Đơn hàng ----------

// Gộp các dòng cùng sản phẩm, giữ thứ tự xuất hiện đầu tiên.
// Không gộp thì hai dòng 3 cái đều qua được khi kho chỉ còn 5.
Status Engine::mergeLines(const std::vector<OrderLine>& lines, std::vector<OrderLine>& merged) const {
    if (lines.empty()) return Status::InvalidInput;
    HashTable seen;  // mã sản phẩm -> vị trí trong merged
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (!isValidQuantity(lines[i].quantity)) return Status::InvalidInput;
        if (productIndex_.find(lines[i].productId) == -1) return Status::NotFound;
        const int at = seen.find(lines[i].productId);
        if (at == -1) {
            seen.insert(lines[i].productId, static_cast<int>(merged.size()));
            merged.push_back(lines[i]);
        } else {
            merged[at].quantity += lines[i].quantity;
            if (!isValidQuantity(merged[at].quantity)) return Status::InvalidInput;
        }
    }
    return Status::Ok;
}

bool Engine::hasStockFor(const Order& order) const {
    for (std::size_t i = 0; i < order.lines.size(); ++i) {
        if (productOf(order.lines[i]).available() < order.lines[i].quantity) return false;
    }
    return true;
}

void Engine::reserveStock(const Order& order) {
    for (std::size_t i = 0; i < order.lines.size(); ++i) {
        productOf(order.lines[i]).reserved += order.lines[i].quantity;
    }
}

Status Engine::placeOrder(const std::string& id, const std::vector<OrderLine>& lines,
                          Time placedAt, Time deadline, int urgency) {
    if (!isCleanText(id) || !isValidUrgency(urgency)) return Status::InvalidInput;
    if (!isValidTime(placedAt) || !isValidTime(deadline) || deadline < placedAt) {
        return Status::InvalidInput;
    }
    if (orderIndex_.find(id) != -1) return Status::Duplicate;

    Order order;
    order.id = id;
    order.placedAt = placedAt;
    order.deadline = deadline;
    order.urgency = urgency;
    const Status merged = mergeLines(lines, order.lines);
    if (merged != Status::Ok) return merged;

    const int slot = orderCount();
    order.state = hasStockFor(order) ? OrderState::Pending : OrderState::WaitingStock;
    orders_.push_back(order);
    orderIndex_.insert(id, slot);
    if (order.state == OrderState::Pending) {
        reserveStock(order);
        pending_.push(slot, keyOf(order));
    }
    return Status::Ok;
}

Status Engine::retryOrder(const std::string& id) {
    const int slot = orderIndex_.find(id);
    if (slot == -1) return Status::NotFound;
    Order& order = orders_[slot];
    if (order.state != OrderState::WaitingStock || !hasStockFor(order)) return Status::NotAllowed;
    reserveStock(order);
    order.state = OrderState::Pending;
    pending_.push(slot, keyOf(order));
    return Status::Ok;
}

Status Engine::shipOrder(const std::string& id, Time now) {
    if (!isValidTime(now)) return Status::InvalidInput;
    const int slot = orderIndex_.find(id);
    if (slot == -1) return Status::NotFound;
    Order& order = orders_[slot];
    if (order.state != OrderState::Pending) return Status::NotAllowed;
    for (std::size_t i = 0; i < order.lines.size(); ++i) {
        const int productSlot = productIndex_.find(order.lines[i].productId);
        Product& p = products_[productSlot];
        p.onHand -= order.lines[i].quantity;
        p.reserved -= order.lines[i].quantity;
        p.lastChange = now;
        recent_.touch(productSlot);
    }
    order.state = OrderState::Completed;
    pending_.remove(slot);
    return Status::Ok;
}

// ---------- MC2 ----------

const Order* Engine::nextOrder() const {
    const int slot = pending_.top();
    return slot == -1 ? nullptr : &orders_[slot];
}

std::vector<const Order*> Engine::nextOrders(int k) const {
    const std::vector<int> slots = pending_.topK(k);
    std::vector<const Order*> result;
    for (std::size_t i = 0; i < slots.size(); ++i) result.push_back(&orders_[slots[i]]);
    return result;
}

std::vector<const Order*> Engine::heapPrefix(int n) const {
    std::vector<const Order*> result;
    for (int i = 0; i < n && i < pending_.size(); ++i) result.push_back(&orders_[pending_.slotAt(i)]);
    return result;
}

int priorityReason(const Order& a, const Order& b) {
    return decidingCriterion(keyOf(a), keyOf(b));
}

// ---------- R1, R2 ----------

Status Engine::changeUrgency(const std::string& id, int urgency) {
    if (!isValidUrgency(urgency)) return Status::InvalidInput;
    const int slot = orderIndex_.find(id);
    if (slot == -1) return Status::NotFound;
    Order& order = orders_[slot];
    if (order.state != OrderState::Pending) return Status::NotAllowed;
    order.urgency = urgency;
    pending_.update(slot, keyOf(order));
    return Status::Ok;
}

Status Engine::cancelOrder(const std::string& id) {
    const int slot = orderIndex_.find(id);
    if (slot == -1) return Status::NotFound;
    Order& order = orders_[slot];
    if (order.state == OrderState::Pending) {
        for (std::size_t i = 0; i < order.lines.size(); ++i) {
            productOf(order.lines[i]).reserved -= order.lines[i].quantity;
        }
        pending_.remove(slot);
    } else if (order.state != OrderState::WaitingStock) {
        return Status::NotAllowed;
    }
    order.state = OrderState::Cancelled;
    return Status::Ok;
}

// ---------- R3 ----------

std::vector<const Product*> Engine::recentProducts() const {
    const std::vector<int> slots = recent_.items();
    std::vector<const Product*> result;
    for (std::size_t i = 0; i < slots.size(); ++i) result.push_back(&products_[slots[i]]);
    return result;
}

Status Engine::setRecentLimit(long long k) {
    if (k < 1 || k > MAX_RECENT_LIMIT) return Status::InvalidInput;
    recent_.setLimit(static_cast<int>(k));
    return Status::Ok;
}

// ---------- Lưu và nạp ----------

SystemState Engine::exportState() const {
    SystemState state;
    state.products = products_;
    state.orders.reserve(orders_.size());
    for (std::size_t i = 0; i < orders_.size(); ++i) {
        Order header = orders_[i];
        header.lines.clear();
        state.orders.push_back(header);
        for (std::size_t j = 0; j < orders_[i].lines.size(); ++j) {
            OrderItemRow row;
            row.orderId = orders_[i].id;
            row.productId = orders_[i].lines[j].productId;
            row.quantity = orders_[i].lines[j].quantity;
            state.items.push_back(row);
        }
    }
    state.recentLimit = recent_.limit();
    const std::vector<int> slots = recent_.items();
    for (std::size_t i = 0; i < slots.size(); ++i) {
        state.recentProductIds.push_back(products_[slots[i]].id);
    }
    return state;
}

static bool fail(std::string& error, const std::string& message) {
    error = message;
    return false;
}

bool Engine::importState(const SystemState& state, std::string& error) {
    Engine fresh;  // dựng riêng, xong xuôi mới đổi chỗ với dữ liệu đang dùng

    for (std::size_t i = 0; i < state.products.size(); ++i) {
        const Product& p = state.products[i];
        if (!isCleanText(p.id) || !isCleanText(p.name)) {
            return fail(error, "Mã hoặc tên sản phẩm không hợp lệ: " + p.id);
        }
        if (p.reserved < 0 || p.reserved > p.onHand || p.onHand > MAX_STOCK) {
            return fail(error, "Số lượng không hợp lệ ở sản phẩm " + p.id);
        }
        if (p.lastChange != 0 && !isValidTime(p.lastChange)) {
            return fail(error, "Thời gian không hợp lệ ở sản phẩm " + p.id);
        }
        if (!fresh.productIndex_.insert(p.id, static_cast<int>(i))) {
            return fail(error, "Trùng mã sản phẩm " + p.id);
        }
    }
    fresh.products_ = state.products;

    for (std::size_t i = 0; i < state.orders.size(); ++i) {
        const Order& o = state.orders[i];
        if (!isCleanText(o.id) || !isValidUrgency(o.urgency) || !isValidTime(o.placedAt) ||
            !isValidTime(o.deadline) || o.deadline < o.placedAt) {
            return fail(error, "Dữ liệu không hợp lệ ở đơn " + o.id);
        }
        if (!fresh.orderIndex_.insert(o.id, static_cast<int>(i))) {
            return fail(error, "Trùng mã đơn " + o.id);
        }
    }
    fresh.orders_ = state.orders;
    for (std::size_t i = 0; i < fresh.orders_.size(); ++i) fresh.orders_[i].lines.clear();

    for (std::size_t i = 0; i < state.items.size(); ++i) {
        const OrderItemRow& row = state.items[i];
        const int slot = fresh.orderIndex_.find(row.orderId);
        if (slot == -1) return fail(error, "Dòng hàng của đơn không tồn tại: " + row.orderId);
        OrderLine line;
        line.productId = row.productId;
        line.quantity = row.quantity;
        fresh.orders_[slot].lines.push_back(line);
    }

    std::vector<long long> held(fresh.products_.size(), 0);
    std::vector<HeapItem> pending;
    for (std::size_t i = 0; i < fresh.orders_.size(); ++i) {
        const Order& o = fresh.orders_[i];
        std::vector<OrderLine> merged;
        if (fresh.mergeLines(o.lines, merged) != Status::Ok || merged.size() != o.lines.size()) {
            return fail(error, "Dòng hàng không hợp lệ ở đơn " + o.id);
        }
        if (o.state != OrderState::Pending) continue;
        for (std::size_t j = 0; j < o.lines.size(); ++j) {
            held[fresh.productIndex_.find(o.lines[j].productId)] += o.lines[j].quantity;
        }
        HeapItem item;
        item.slot = static_cast<int>(i);
        item.key = keyOf(o);
        pending.push_back(item);
    }
    for (std::size_t i = 0; i < held.size(); ++i) {
        if (held[i] != fresh.products_[i].reserved) {
            return fail(error, "Lượng hàng giữ không khớp các đơn chờ xử lý ở sản phẩm " +
                                   fresh.products_[i].id);
        }
    }
    fresh.pending_.build(pending);

    if (fresh.setRecentLimit(state.recentLimit) != Status::Ok ||
        static_cast<long long>(state.recentProductIds.size()) > state.recentLimit) {
        return fail(error, "Giới hạn K không hợp lệ");
    }
    // Đưa vào từ cũ đến mới để mục mới nhất nằm ở đầu.
    for (std::size_t i = state.recentProductIds.size(); i-- > 0;) {
        const int slot = fresh.productIndex_.find(state.recentProductIds[i]);
        const int sizeBefore = fresh.recent_.size();
        if (slot != -1) fresh.recent_.touch(slot);
        if (fresh.recent_.size() == sizeBefore) {
            return fail(error, "Danh sách gần đây có mã trùng hoặc không tồn tại: " +
                                   state.recentProductIds[i]);
        }
    }

    swap(fresh);
    error.clear();
    return true;
}

void Engine::swap(Engine& other) {
    products_.swap(other.products_);
    orders_.swap(other.orders_);
    productIndex_.swap(other.productIndex_);
    orderIndex_.swap(other.orderIndex_);
    pending_.swap(other.pending_);
    recent_.swap(other.recent_);
}
