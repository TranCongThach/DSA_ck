// Nghiệp vụ kho và đơn hàng. Mọi thao tác kiểm tra hết điều kiện rồi mới sửa
// dữ liệu, nên thao tác trả về khác Ok thì không có gì thay đổi.
#ifndef ENGINE_H
#define ENGINE_H

#include <string>
#include <vector>
#include "hash_table.h"
#include "indexed_heap.h"
#include "recent_list.h"
#include "types.h"

// YYYYMMDDHHMM có phải một thời điểm có thật không (xét cả năm nhuận).
bool isValidTime(Time t);

// Tiêu chí đã quyết định thứ tự giữa hai đơn: 1 mức khẩn cấp, 2 hạn giao,
// 3 giờ đặt, 4 mã đơn; 0 nếu cùng một đơn.
int priorityReason(const Order& a, const Order& b);

class Engine {
public:
    Engine() {}

    // --- Kho ---
    // Sản phẩm mới có tồn kho 0. Muốn có hàng thì gọi restock.
    Status addProduct(const std::string& id, const std::string& name);
    Status restock(const std::string& productId, long long quantity, Time now);

    // --- MC1: con trỏ chỉ dùng được đến lần thêm sản phẩm hoặc đơn tiếp theo ---
    const Product* findProduct(const std::string& id) const;  // nullptr nếu không có
    const Order* findOrder(const std::string& id) const;      // nullptr nếu không có

    // --- Đơn hàng ---
    // Đủ hàng: giữ hàng, đơn thành Pending. Thiếu bất kỳ mặt hàng nào: WaitingStock,
    // không giữ gì. Cả hai trường hợp đều trả về Ok, xem trạng thái qua findOrder.
    // Các dòng trùng sản phẩm được gộp lại.
    // NotFound: có mã sản phẩm không tồn tại. Duplicate: trùng mã đơn.
    Status placeOrder(const std::string& id, const std::vector<OrderLine>& lines,
                      Time placedAt, Time deadline, int urgency);
    // Kiểm tra lại đơn đang chờ hàng. NotAllowed nếu vẫn thiếu hoặc đơn không ở WaitingStock.
    Status retryOrder(const std::string& id);
    Status shipOrder(const std::string& id, Time now);

    // --- MC2 ---
    const Order* nextOrder() const;  // nullptr nếu không còn đơn đủ điều kiện
    // Tối đa k đơn kế tiếp theo đúng thứ tự xử lý, không làm đổi heap. O(k log k).
    // Con trỏ trả về chỉ dùng được đến lần thêm sản phẩm hoặc đơn tiếp theo (như MC1).
    std::vector<const Order*> nextOrders(int k) const;
    // Tối đa n đơn theo vị trí trong mảng heap (vị trí 0 là gốc). Chỉ để in cây khi demo.
    // Con trỏ trả về chỉ dùng được đến lần thêm sản phẩm hoặc đơn tiếp theo (như MC1).
    std::vector<const Order*> heapPrefix(int n) const;

    // --- R1, R2 ---
    Status changeUrgency(const std::string& id, int urgency);
    Status cancelOrder(const std::string& id);

    // --- R3 ---
    std::vector<const Product*> recentProducts() const;  // mới nhất trước
    Status setRecentLimit(long long k);
    int recentLimit() const { return recent_.limit(); }

    int productCount() const { return static_cast<int>(products_.size()); }
    int orderCount() const { return static_cast<int>(orders_.size()); }
    int pendingCount() const { return pending_.size(); }

    // --- Trao đổi với tầng lưu trữ ---
    SystemState exportState() const;
    // Kiểm tra toàn bộ trước khi nhận. Trả về false và giữ dữ liệu cũ nếu có lỗi.
    bool importState(const SystemState& state, std::string& error);

private:
    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;

    Product& productOf(const OrderLine& line) { return products_[productIndex_.find(line.productId)]; }
    const Product& productOf(const OrderLine& line) const {
        return products_[productIndex_.find(line.productId)];
    }
    bool hasStockFor(const Order& order) const;
    void reserveStock(const Order& order);
    Status mergeLines(const std::vector<OrderLine>& lines, std::vector<OrderLine>& merged) const;
    void swap(Engine& other);

    std::vector<Product> products_;
    std::vector<Order> orders_;
    HashTable productIndex_;  // mã sản phẩm -> vị trí trong products_
    HashTable orderIndex_;    // mã đơn -> vị trí trong orders_
    IndexedHeap pending_;     // đúng các đơn đang ở Pending
    RecentList recent_;       // theo vị trí trong products_
};

#endif
