// Tầng giao diện dòng lệnh: đọc lệnh, gọi Engine và in kết quả.
#include "menu.h"

#include <cctype>
#include <climits>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "../storage/csv_storage.h"

namespace {

std::string trim(const std::string& s) {
    std::size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) {
        ++start;
    }
    std::size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) {
        --end;
    }
    return s.substr(start, end - start);
}

bool readLine(std::istream& in, std::string& out) {
    std::string raw;
    if (!std::getline(in, raw)) return false;
    out = trim(raw);
    return true;
}

bool parseLongLong(const std::string& s, long long& out) {
    if (s.empty()) return false;
    std::size_t i = 0;
    bool neg = false;
    if (s[0] == '-') {
        neg = true;
        i = 1;
    } else if (s[0] == '+') {
        i = 1;
    }
    if (i >= s.size()) return false;

    unsigned long long acc = 0;
    unsigned long long limit = neg ? (static_cast<unsigned long long>(LLONG_MAX) + 1ULL)
                                   : static_cast<unsigned long long>(LLONG_MAX);
    for (; i < s.size(); ++i) {
        unsigned char ch = static_cast<unsigned char>(s[i]);
        if (!std::isdigit(ch)) return false;
        unsigned long long d = static_cast<unsigned long long>(ch - '0');
        if (acc > (limit - d) / 10ULL) return false;
        acc = acc * 10ULL + d;
    }
    if (neg) {
        if (acc == static_cast<unsigned long long>(LLONG_MAX) + 1ULL) {
            out = LLONG_MIN;
        } else {
            out = -static_cast<long long>(acc);
        }
    } else {
        out = static_cast<long long>(acc);
    }
    return true;
}

bool parseInt(const std::string& s, int& out) {
    long long v = 0;
    if (!parseLongLong(s, v)) return false;
    if (v < INT_MIN || v > INT_MAX) return false;
    out = static_cast<int>(v);
    return true;
}

bool parseDeadline(const std::string& s, Time& out) {
    if (s.size() != 16) return false;
    if (s[4] != '-' || s[7] != '-' || s[10] != ' ' || s[13] != ':') return false;
    const int digitPos[12] = {0, 1, 2, 3, 5, 6, 8, 9, 11, 12, 14, 15};
    for (int k = 0; k < 12; ++k) {
        if (!std::isdigit(static_cast<unsigned char>(s[digitPos[k]]))) return false;
    }
    Time t = 0;
    for (int k = 0; k < 12; ++k) {
        t = t * 10 + (s[digitPos[k]] - '0');
    }
    out = t;
    return true;
}

bool parseOrderLine(const std::string& s, OrderLine& line) {
    // Tách ở khoảng trắng cuối cùng, vì mã sản phẩm có thể chứa khoảng trắng.
    const std::size_t space = s.find_last_of(" \t");
    if (space == std::string::npos) return false;
    const std::string productId = trim(s.substr(0, space));
    const std::size_t qStart = space + 1;
    long long qty = 0;
    if (!parseLongLong(s.substr(qStart), qty)) return false;
    line.productId = productId;
    line.quantity = qty;
    return true;
}

Time currentTime() {
    std::time_t raw = std::time(nullptr);
    std::tm* lt = std::localtime(&raw);
    if (!lt) return 0;
    long long y = lt->tm_year + 1900;
    long long m = lt->tm_mon + 1;
    long long d = lt->tm_mday;
    long long H = lt->tm_hour;
    long long M = lt->tm_min;
    return (((y * 100LL + m) * 100LL + d) * 100LL + H) * 100LL + M;
}

std::string formatTime(Time t) {
    if (t == 0) return "chưa có";
    long long min = t % 100;
    t /= 100;
    long long hour = t % 100;
    t /= 100;
    long long day = t % 100;
    t /= 100;
    long long month = t % 100;
    long long year = t / 100;

    std::ostringstream oss;
    oss << std::setfill('0') << std::setw(4) << year << '-'
        << std::setw(2) << month << '-'
        << std::setw(2) << day << ' '
        << std::setw(2) << hour << ':'
        << std::setw(2) << min;
    return oss.str();
}

const char* orderStateLabel(OrderState state) {
    switch (state) {
        case OrderState::WaitingStock: return "Chờ hàng";
        case OrderState::Pending:      return "Chờ xử lý";
        case OrderState::Completed:    return "Hoàn thành";
        case OrderState::Cancelled:    return "Đã hủy";
    }
    return "Không xác định";
}

const char* urgencyLabel(int urgency) {
    switch (urgency) {
        case 1: return "1 (Thường)";
        case 2: return "2 (Gấp)";
        case 3: return "3 (Khẩn cấp)";
    }
    return "Không xác định";
}

void printProduct(std::ostream& out, const Product& p) {
    out << "Mã: " << p.id
        << " | Tên: " << p.name
        << " | Tồn thực tế: " << p.onHand
        << " | Đã giữ: " << p.reserved
        << " | Khả dụng: " << p.available()
        << " | Đổi gần nhất: " << formatTime(p.lastChange) << "\n";
}

void printOrder(std::ostream& out, const Order& ord) {
    out << "Mã đơn: " << ord.id
        << " | Trạng thái: " << orderStateLabel(ord.state)
        << " | Mức: " << urgencyLabel(ord.urgency)
        << " | Giờ đặt: " << formatTime(ord.placedAt)
        << " | Hạn giao: " << formatTime(ord.deadline) << "\n";
    for (std::size_t i = 0; i < ord.lines.size(); ++i) {
        out << "  - " << ord.lines[i].productId << ": " << ord.lines[i].quantity << "\n";
    }
}

void printOrderNotAllowed(std::ostream& out, const Engine& engine, const std::string& id,
                          const char* prefix) {
    const Order* ord = engine.findOrder(id);
    if (ord) {
        out << prefix << " (trạng thái hiện tại: " << orderStateLabel(ord->state) << ").\n";
    } else {
        out << prefix << ".\n";
    }
}

void printMenu(std::ostream& out) {
    out << "\n--- MENU ---\n"
        << "1. Thêm sản phẩm\n"
        << "2. Nhập kho\n"
        << "3. Tra sản phẩm\n"
        << "4. Đặt đơn\n"
        << "5. Tra đơn\n"
        << "6. Đơn cần xử lý tiếp theo\n"
        << "7. Đổi mức khẩn cấp\n"
        << "8. Hủy đơn\n"
        << "9. Xuất kho đơn\n"
        << "10. Kiểm tra lại đơn chờ hàng\n"
        << "11. Sản phẩm biến động gần đây\n"
        << "12. Đổi K\n"
        << "13. Lưu\n"
        << "14. Xem k đơn kế tiếp\n"
        << "15. Xem heap đơn chờ (4 tầng đầu)\n"
        << "0. Lưu và thoát\n"
        << "Chọn lệnh: ";
}

bool handleAddProduct(Engine& engine, std::istream& in, std::ostream& out) {
    std::string id, name;
    out << "Mã sản phẩm: ";
    if (!readLine(in, id)) return false;
    out << "Tên sản phẩm: ";
    if (!readLine(in, name)) return false;

    Status st = engine.addProduct(id, name);
    switch (st) {
        case Status::Ok:           out << "Đã thêm sản phẩm.\n"; break;
        case Status::Duplicate:    out << "Mã sản phẩm đã tồn tại.\n"; break;
        case Status::InvalidInput: out << "Thông tin sản phẩm không hợp lệ.\n"; break;
        case Status::NotFound:     out << "Không tìm thấy dữ liệu.\n"; break;
        case Status::NotAllowed:   out << "Thao tác không được phép.\n"; break;
    }
    return true;
}

bool handleRestock(Engine& engine, std::istream& in, std::ostream& out) {
    std::string id, qtyStr;
    out << "Mã sản phẩm: ";
    if (!readLine(in, id)) return false;
    out << "Số lượng: ";
    if (!readLine(in, qtyStr)) return false;

    long long qty = 0;
    if (!parseLongLong(qtyStr, qty)) {
        out << "Giá trị không hợp lệ\n";
        return true;
    }

    Status st = engine.restock(id, qty, currentTime());
    switch (st) {
        case Status::Ok:           out << "Đã nhập kho.\n"; break;
        case Status::NotFound:     out << "Không tìm thấy sản phẩm.\n"; break;
        case Status::InvalidInput: out << "Số lượng không hợp lệ hoặc vượt giới hạn tồn kho.\n"; break;
        case Status::Duplicate:    out << "Dữ liệu bị trùng.\n"; break;
        case Status::NotAllowed:   out << "Không thể nhập kho.\n"; break;
    }
    return true;
}

bool handleFindProduct(const Engine& engine, std::istream& in, std::ostream& out) {
    std::string id;
    out << "Mã sản phẩm: ";
    if (!readLine(in, id)) return false;

    const Product* p = engine.findProduct(id);
    if (!p) {
        out << "Không tìm thấy sản phẩm.\n";
    } else {
        printProduct(out, *p);
    }
    return true;
}

bool handlePlaceOrder(Engine& engine, std::istream& in, std::ostream& out) {
    std::string id, deadlineStr, urgencyStr;
    out << "Mã đơn: ";
    if (!readLine(in, id)) return false;
    out << "Hạn giao (YYYY-MM-DD HH:MM): ";
    if (!readLine(in, deadlineStr)) return false;
    out << "Mức khẩn cấp (1-3): ";
    if (!readLine(in, urgencyStr)) return false;

    Time deadline = 0;
    int urgency = 0;
    if (!parseDeadline(deadlineStr, deadline) || !parseInt(urgencyStr, urgency)) {
        out << "Giá trị không hợp lệ\n";
        return true;
    }

    std::vector<OrderLine> lines;
    out << "Nhập từng dòng 'mã số_lượng' (dòng trống để kết thúc):\n";
    while (true) {
        std::string row;
        if (!readLine(in, row)) return false;
        if (row.empty()) break;
        OrderLine line;
        if (!parseOrderLine(row, line)) {
            out << "Giá trị không hợp lệ\n";
            return true;
        }
        lines.push_back(line);
    }

    Status st = engine.placeOrder(id, lines, currentTime(), deadline, urgency);
    switch (st) {
        case Status::Ok: {
            const Order* ord = engine.findOrder(id);
            if (ord && ord->state == OrderState::Pending) {
                out << "Đã đặt đơn (đã giữ đủ hàng).\n";
            } else {
                out << "Đã đặt đơn (đang chờ hàng).\n";
            }
            break;
        }
        case Status::Duplicate:    out << "Mã đơn đã tồn tại.\n"; break;
        case Status::NotFound:     out << "Có mã sản phẩm không tồn tại.\n"; break;
        case Status::InvalidInput: 
            out << "Đơn không hợp lệ: cần mã đơn, ít nhất một dòng hàng, số lượng dương, "
                << "mức 1 đến 3, hạn giao có thật và không sớm hơn giờ đặt.\n";
            break;
        case Status::NotAllowed:   out << "Không thể đặt đơn.\n"; break;
    }
    return true;
}

bool handleFindOrder(const Engine& engine, std::istream& in, std::ostream& out) {
    std::string id;
    out << "Mã đơn: ";
    if (!readLine(in, id)) return false;

    const Order* ord = engine.findOrder(id);
    if (!ord) {
        out << "Không tìm thấy đơn hàng.\n";
    } else {
        printOrder(out, *ord);
    }
    return true;
}

const char* reasonLabel(int criterion) {
    switch (criterion) {
        case 1: return "mức khẩn cấp cao hơn";
        case 2: return "cùng mức, hạn giao sớm hơn";
        case 3: return "cùng mức và hạn giao, đặt sớm hơn";
        case 4: return "trùng cả mức, hạn giao, giờ đặt; mã đơn nhỏ hơn";
        default: return "";
    }
}

void handleNextOrder(const Engine& engine, std::ostream& out) {
    const std::vector<const Order*> two = engine.nextOrders(2);
    if (two.empty()) {
        out << "Không có đơn cần xử lý\n";
        return;
    }
    printOrder(out, *two[0]);
    if (two.size() == 2) {
        out << "Đứng trước " << two[1]->id << " vì "
            << reasonLabel(priorityReason(*two[0], *two[1])) << ".\n";
    }
}

// Lệnh 14: xem k đơn kế tiếp mà không lấy đơn nào ra.
bool handleNextOrders(const Engine& engine, std::istream& in, std::ostream& out) {
    std::string kStr;
    out << "Số đơn muốn xem: ";
    if (!readLine(in, kStr)) return false;
    int k = 0;
    if (!parseInt(kStr, k) || k <= 0) {
        out << "Giá trị không hợp lệ\n";
        return true;
    }
    const std::vector<const Order*> list = engine.nextOrders(k);
    if (list.empty()) {
        out << "Không có đơn cần xử lý\n";
        return true;
    }
    for (std::size_t i = 0; i < list.size(); ++i) {
        out << (i + 1) << ". ";
        printOrder(out, *list[i]);
    }
    if (static_cast<int>(list.size()) < k) {
        out << "Chỉ có " << list.size() << " đơn đang chờ xử lý.\n";
    }
    return true;
}

// Lệnh 15: in 4 tầng đầu của heap theo vị trí trong mảng, để trace khi demo.
void handleShowHeap(const Engine& engine, std::ostream& out) {
    const std::vector<const Order*> nodes = engine.heapPrefix(15);
    if (nodes.empty()) {
        out << "Heap rỗng\n";
        return;
    }
    int levelStart = 0;
    for (int level = 0; levelStart < static_cast<int>(nodes.size()); ++level) {
        out << "Tầng " << level << ":";
        const int levelEnd = 2 * levelStart + 1;
        for (int i = levelStart; i < levelEnd && i < static_cast<int>(nodes.size()); ++i) {
            out << "  [" << i << "] " << nodes[i]->id << " (mức " << nodes[i]->urgency << ")";
        }
        out << "\n";
        levelStart = levelEnd;
    }
    if (engine.pendingCount() > static_cast<int>(nodes.size())) {
        out << "... còn " << engine.pendingCount() - static_cast<int>(nodes.size())
            << " đơn ở các tầng dưới.\n";
    }
}

bool handleChangeUrgency(Engine& engine, std::istream& in, std::ostream& out) {
    std::string id, urgencyStr;
    out << "Mã đơn: ";
    if (!readLine(in, id)) return false;
    out << "Mức khẩn cấp mới (1-3): ";
    if (!readLine(in, urgencyStr)) return false;

    int urgency = 0;
    if (!parseInt(urgencyStr, urgency)) {
        out << "Giá trị không hợp lệ\n";
        return true;
    }

    Status st = engine.changeUrgency(id, urgency);
    switch (st) {
        case Status::Ok:           out << "Đã đổi mức khẩn cấp.\n"; break;
        case Status::NotFound:     out << "Không tìm thấy đơn hàng.\n"; break;
        case Status::InvalidInput: out << "Mức khẩn cấp không hợp lệ.\n"; break;
        case Status::NotAllowed:
            printOrderNotAllowed(out, engine, id, "Không thể đổi mức khẩn cấp");
            break;
        case Status::Duplicate:    out << "Dữ liệu bị trùng.\n"; break;
    }
    return true;
}

bool handleCancelOrder(Engine& engine, std::istream& in, std::ostream& out) {
    std::string id;
    out << "Mã đơn: ";
    if (!readLine(in, id)) return false;

    Status st = engine.cancelOrder(id);
    switch (st) {
        case Status::Ok:           out << "Đã hủy đơn.\n"; break;
        case Status::NotFound:     out << "Không tìm thấy đơn hàng.\n"; break;
        case Status::InvalidInput: out << "Mã đơn không hợp lệ.\n"; break;
        case Status::NotAllowed:
            printOrderNotAllowed(out, engine, id, "Không thể hủy đơn");
            break;
        case Status::Duplicate:    out << "Dữ liệu bị trùng.\n"; break;
    }
    return true;
}

bool handleShipOrder(Engine& engine, std::istream& in, std::ostream& out) {
    std::string id;
    out << "Mã đơn: ";
    if (!readLine(in, id)) return false;

    Status st = engine.shipOrder(id, currentTime());
    switch (st) {
        case Status::Ok:           out << "Đã xuất kho đơn.\n"; break;
        case Status::NotFound:     out << "Không tìm thấy đơn hàng.\n"; break;
        case Status::InvalidInput: out << "Mã đơn không hợp lệ.\n"; break;
        case Status::NotAllowed:
            printOrderNotAllowed(out, engine, id, "Không thể xuất kho đơn");
            break;
        case Status::Duplicate:    out << "Dữ liệu bị trùng.\n"; break;
    }
    return true;
}

bool handleRetryOrder(Engine& engine, std::istream& in, std::ostream& out) {
    std::string id;
    out << "Mã đơn: ";
    if (!readLine(in, id)) return false;

    Status st = engine.retryOrder(id);
    switch (st) {
        case Status::Ok:           out << "Đơn đã đủ hàng và chuyển sang chờ xử lý.\n"; break;
        case Status::NotFound:     out << "Không tìm thấy đơn hàng.\n"; break;
        case Status::InvalidInput: out << "Mã đơn không hợp lệ.\n"; break;
        case Status::NotAllowed:
            if (engine.findOrder(id)->state == OrderState::WaitingStock) {
                out << "Kho vẫn chưa đủ hàng cho đơn này (trạng thái hiện tại: Chờ hàng).\n";
            } else {
                printOrderNotAllowed(out, engine, id, "Chỉ kiểm tra lại được đơn đang chờ hàng");
            }
            break;
        case Status::Duplicate:    out << "Dữ liệu bị trùng.\n"; break;
    }
    return true;
}

void handleRecentProducts(const Engine& engine, std::ostream& out) {
    std::vector<const Product*> list = engine.recentProducts();
    if (list.empty()) {
        out << "Chưa có biến động\n";
        return;
    }
    for (std::size_t i = 0; i < list.size(); ++i) {
        printProduct(out, *list[i]);
    }
}

bool handleSetRecentLimit(Engine& engine, std::istream& in, std::ostream& out) {
    std::string kStr;
    out << "Nhập K: ";
    if (!readLine(in, kStr)) return false;

    long long k = 0;
    if (!parseLongLong(kStr, k)) {
        out << "Giá trị không hợp lệ\n";
        return true;
    }

    Status st = engine.setRecentLimit(k);
    switch (st) {
        case Status::Ok:           out << "Đã đổi K.\n"; break;
        case Status::InvalidInput: out << "Giá trị K không hợp lệ.\n"; break;
        case Status::NotFound:     out << "Không tìm thấy dữ liệu.\n"; break;
        case Status::Duplicate:    out << "Dữ liệu bị trùng.\n"; break;
        case Status::NotAllowed:   out << "Không thể đổi K.\n"; break;
    }
    return true;
}

bool handleSave(const Engine& engine, const std::string& dataDir, std::ostream& out) {
    std::string error;
    if (!saveState(dataDir, engine.exportState(), error)) {
        out << "Lưu dữ liệu thất bại: " << error << "\n";
        return false;
    }
    out << "Đã lưu dữ liệu.\n";
    return true;
}

}  // namespace

void runMenu(Engine& engine, const std::string& dataDir, std::istream& in, std::ostream& out) {
    while (true) {
        printMenu(out);
        std::string choiceStr;
        if (!readLine(in, choiceStr)) return;

        int choice = -1;
        if (!parseInt(choiceStr, choice)) {
            out << "Giá trị không hợp lệ\n";
            continue;
        }

        bool ok = true;
        switch (choice) {
            case 1:  ok = handleAddProduct(engine, in, out); break;
            case 2:  ok = handleRestock(engine, in, out); break;
            case 3:  ok = handleFindProduct(engine, in, out); break;
            case 4:  ok = handlePlaceOrder(engine, in, out); break;
            case 5:  ok = handleFindOrder(engine, in, out); break;
            case 6:  handleNextOrder(engine, out); break;
            case 7:  ok = handleChangeUrgency(engine, in, out); break;
            case 8:  ok = handleCancelOrder(engine, in, out); break;
            case 9:  ok = handleShipOrder(engine, in, out); break;
            case 10: ok = handleRetryOrder(engine, in, out); break;
            case 11: handleRecentProducts(engine, out); break;
            case 12: ok = handleSetRecentLimit(engine, in, out); break;
            case 13: handleSave(engine, dataDir, out); break;
            case 14: ok = handleNextOrders(engine, in, out); break;
            case 15: handleShowHeap(engine, out); break;
            case 0:
                if (handleSave(engine, dataDir, out)) return;
                break;
            default:
                out << "Lệnh không hợp lệ.\n";
                break;
        }
        if (!ok) return;
    }
}
