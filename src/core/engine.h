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

class Engine {
public:
    Engine() {}

    // --- Kho ---
    // O(1) trung bình: thêm vào mảng products_ và bảng băm productIndex_.
    // Sản phẩm mới có tồn kho 0. Muốn có hàng thì gọi restock.
    Status addProduct(const std::string& id, const std::string& name);

    // O(1) trung bình: tra bảng băm, cộng tồn kho và đưa sản phẩm lên đầu R3.
    Status restock(const std::string& productId, long long quantity, Time now);

    // --- MC1: con trỏ chỉ dùng được đến lần thêm sản phẩm hoặc đơn tiếp theo ---
    // O(1) trung bình: tra mã bằng bảng băm nối chuỗi (Separate Chaining).
    const Product* findProduct(const std::string& id) const;  // nullptr nếu không có
    const Order* findOrder(const std::string& id) const;      // nullptr nếu không có

    // --- Đơn hàng ---
    // O(m) trung bình với m là số dòng hàng của đơn (mergeLines + tra/giữ hàng);
    // thêm O(log P) nếu đơn vào Pending (P là số đơn đang chờ trong heap).
    // Đủ hàng: giữ hàng, đơn thành Pending. Thiếu bất kỳ mặt hàng nào: WaitingStock,
    // không giữ gì. Cả hai trường hợp đều trả về Ok, xem trạng thái qua findOrder.
    // Các dòng trùng sản phẩm được gộp lại.
    // NotFound: có mã sản phẩm không tồn tại. Duplicate: trùng mã đơn.
    Status placeOrder(const std::string& id, const std::vector<OrderLine>& lines,
                      Time placedAt, Time deadline, int urgency);

    // O(m + log P): kiểm tra lại đơn đang chờ hàng và đẩy vào heap nếu đủ hàng.
    // NotAllowed nếu vẫn thiếu hoặc đơn không ở WaitingStock.
    Status retryOrder(const std::string& id);

    // O(m + log P): trừ tồn kho thực tế, đưa từng sản phẩm lên đầu R3 và xóa khỏi heap.
    Status shipOrder(const std::string& id, Time now);

    // --- MC2 ---
    // O(1): chỉ đọc phần tử đầu heap, không xóa.
    const Order* nextOrder() const;  // nullptr nếu không còn đơn đủ điều kiện

    // --- R1, R2 ---
    // O(log P): tìm đơn trong O(1) qua bảng băm, cập nhật vị trí trong IndexedHeap.
    Status changeUrgency(const std::string& id, int urgency);

    // O(m + log P): hoàn lại hàng giữ (nếu đang Pending) và xóa khỏi heap.
    Status cancelOrder(const std::string& id);

    // --- R3 ---
    // O(K): duyệt K phần tử đầu của danh sách liên kết đôi (mới nhất trước).
    std::vector<const Product*> recentProducts() const;
    // O(max(0, size - K)): nếu K nhỏ hơn số phần tử hiện tại thì cắt bớt ở cuối.
    Status setRecentLimit(long long k);
    int recentLimit() const { return recent_.limit(); }

    int productCount() const { return static_cast<int>(products_.size()); }
    int orderCount() const { return static_cast<int>(orders_.size()); }
    int pendingCount() const { return pending_.size(); }

    // --- Trao đổi với tầng lưu trữ ---
    // O(N + M + K) với N là số sản phẩm, M là tổng số đơn + dòng hàng.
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