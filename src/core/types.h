// Kiểu dữ liệu dùng chung cho cả ba tầng.
#ifndef TYPES_H
#define TYPES_H

#include <string>
#include <vector>

typedef long long Time;  // YYYYMMDDHHMM, so sánh trực tiếp được

enum class Status { Ok, NotFound, Duplicate, InvalidInput, NotAllowed };

// Giá trị số được ghi vào file CSV, không đổi thứ tự.
enum class OrderState { WaitingStock = 0, Pending = 1, Completed = 2, Cancelled = 3 };

const int MIN_URGENCY = 1;  // Thường
const int MAX_URGENCY = 3;  // Khẩn cấp
const long long MAX_QUANTITY = 1000000000LL;     // một dòng đơn hoặc một lần nhập
const long long MAX_STOCK = 1000000000000LL;     // tồn kho của một sản phẩm
const long long MAX_RECENT_LIMIT = 1000000LL;    // giới hạn trên của K
const int DEFAULT_RECENT_LIMIT = 10;

struct Product {
    std::string id;
    std::string name;
    long long onHand;    // tồn kho thực tế
    long long reserved;  // đã giữ cho các đơn chờ xử lý
    Time lastChange;     // lần tồn kho thực tế đổi gần nhất, 0 nếu chưa có

    long long available() const { return onHand - reserved; }
};

struct OrderLine {
    std::string productId;
    long long quantity;
};

struct Order {
    std::string id;
    std::vector<OrderLine> lines;
    Time placedAt;
    Time deadline;
    int urgency;
    OrderState state;
};

// Một dòng của order_items.csv.
struct OrderItemRow {
    std::string orderId;
    std::string productId;
    long long quantity;
};

// Ảnh chụp dữ liệu để lưu và nạp. Trong đây Order::lines luôn rỗng,
// các dòng hàng nằm ở items. Engine là nơi ghép lại và kiểm tra.
struct SystemState {
    std::vector<Product> products;
    std::vector<Order> orders;
    std::vector<OrderItemRow> items;
    long long recentLimit;
    std::vector<std::string> recentProductIds;  // mới nhất đứng trước

    SystemState() : recentLimit(DEFAULT_RECENT_LIMIT) {}
};

#endif
