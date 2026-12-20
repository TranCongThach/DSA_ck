#include "csv_storage.h"

#include <climits>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace {

const char* PRODUCT_HEADER = "product_id,name,on_hand,reserved,last_change";
const char* ORDER_HEADER = "order_id,placed_at,deadline,urgency,state";
const char* ORDER_ITEM_HEADER = "order_id,product_id,quantity";

std::string joinPath(const std::string& dir, const std::string& name) {
    if (dir.empty()) {
        return name;
    }
    char last = dir[dir.size() - 1];
    if (last == '/' || last == '\\') {
        return dir + name;
    }
    return dir + "/" + name;
}

std::string formatError(const std::string& fileName, int lineNo, const std::string& reason) {
    std::ostringstream oss;
    oss << fileName << ":" << lineNo << ": " << reason;
    return oss.str();
}

// Tách dòng CSV theo dấu phẩy; giữ nguyên ô rỗng ở cuối nếu có.
std::vector<std::string> splitCsvLine(const std::string& line) {
    std::vector<std::string> cols;
    std::size_t start = 0;
    while (true) {
        std::size_t pos = line.find(',', start);
        if (pos == std::string::npos) {
            cols.push_back(line.substr(start));
            break;
        }
        cols.push_back(line.substr(start, pos - start));
        start = pos + 1;
    }
    return cols;
}

// Đọc số nguyên chặt: toàn bộ chuỗi là số nguyên hợp lệ, không khoảng trắng, không tràn long long.
bool parseStrictLongLong(const std::string& s, long long& out) {
    if (s.empty()) {
        return false;
    }
    std::size_t i = 0;
    bool neg = false;
    if (s[0] == '-') {
        neg = true;
        i = 1;
    }
    if (i >= s.size()) {
        return false;
    }
    long long val = 0;
    for (; i < s.size(); ++i) {
        char c = s[i];
        if (c < '0' || c > '9') {
            return false;
        }
        int d = c - '0';
        if (!neg) {
            if (val > (LLONG_MAX - d) / 10) {
                return false;
            }
            val = val * 10 + d;
        } else {
            // Cộng dồn theo số âm để tránh tràn khi gặp LLONG_MIN.
            if (val < (LLONG_MIN + d) / 10) {
                return false;
            }
            val = val * 10 - d;
        }
    }
    out = val;
    return true;
}

// Đọc từng dòng không rỗng từ file CSV, xử lý BOM UTF-8 ở dòng 1 và CRLF.
class CsvLineReader {
public:
    CsvLineReader(const std::string& path, const std::string& fileName)
        : in_(path.c_str(), std::ios::binary), fileName_(fileName), lineNo_(0) {}

    bool isOpen() const { return in_.is_open(); }
    int lineNo() const { return lineNo_; }
    const std::string& fileName() const { return fileName_; }

    bool nextLine(std::string& out) {
        std::string line;
        while (std::getline(in_, line)) {
            ++lineNo_;
            if (!line.empty() && line[line.size() - 1] == '\r') {
                line.erase(line.size() - 1);
            }
            if (lineNo_ == 1 && line.size() >= 3 &&
                static_cast<unsigned char>(line[0]) == 0xEF &&
                static_cast<unsigned char>(line[1]) == 0xBB &&
                static_cast<unsigned char>(line[2]) == 0xBF) {
                line.erase(0, 3);
            }
            if (line.empty()) {
                continue;
            }
            out = line;
            return true;
        }
        return false;
    }

private:
    std::ifstream in_;
    std::string fileName_;
    int lineNo_;
};

bool loadProducts(CsvLineReader& reader, SystemState& state, std::string& error) {
    std::string line;
    if (!reader.nextLine(line)) {
        error = formatError(reader.fileName(), 1, "thiếu dòng tiêu đề");
        return false;
    }
    if (line != PRODUCT_HEADER) {
        error = formatError(reader.fileName(), reader.lineNo(), "sai dòng tiêu đề");
        return false;
    }
    while (reader.nextLine(line)) {
        std::vector<std::string> cols = splitCsvLine(line);
        if (cols.size() != 5) {
            error = formatError(reader.fileName(), reader.lineNo(), "sai số cột");
            return false;
        }
        Product p;
        p.id = cols[0];
        p.name = cols[1];
        if (!parseStrictLongLong(cols[2], p.onHand)) {
            error = formatError(reader.fileName(), reader.lineNo(), "on_hand không hợp lệ");
            return false;
        }
        if (!parseStrictLongLong(cols[3], p.reserved)) {
            error = formatError(reader.fileName(), reader.lineNo(), "reserved không hợp lệ");
            return false;
        }
        if (!parseStrictLongLong(cols[4], p.lastChange)) {
            error = formatError(reader.fileName(), reader.lineNo(), "last_change không hợp lệ");
            return false;
        }
        state.products.push_back(p);
    }
    return true;
}

bool loadOrders(CsvLineReader& reader, SystemState& state, std::string& error) {
    std::string line;
    if (!reader.nextLine(line)) {
        error = formatError(reader.fileName(), 1, "thiếu dòng tiêu đề");
        return false;
    }
    if (line != ORDER_HEADER) {
        error = formatError(reader.fileName(), reader.lineNo(), "sai dòng tiêu đề");
        return false;
    }
    while (reader.nextLine(line)) {
        std::vector<std::string> cols = splitCsvLine(line);
        if (cols.size() != 5) {
            error = formatError(reader.fileName(), reader.lineNo(), "sai số cột");
            return false;
        }
        Order o;
        o.id = cols[0];
        if (!parseStrictLongLong(cols[1], o.placedAt)) {
            error = formatError(reader.fileName(), reader.lineNo(), "placed_at không hợp lệ");
            return false;
        }
        if (!parseStrictLongLong(cols[2], o.deadline)) {
            error = formatError(reader.fileName(), reader.lineNo(), "deadline không hợp lệ");
            return false;
        }
        long long urg = 0;
        if (!parseStrictLongLong(cols[3], urg) || urg < INT_MIN || urg > INT_MAX) {
            error = formatError(reader.fileName(), reader.lineNo(), "urgency không hợp lệ");
            return false;
        }
        o.urgency = static_cast<int>(urg);
        long long st = 0;
        if (!parseStrictLongLong(cols[4], st) || st < 0 || st > 3) {
            error = formatError(reader.fileName(), reader.lineNo(), "state không hợp lệ");
            return false;
        }
        o.state = static_cast<OrderState>(st);
        state.orders.push_back(o);
    }
    return true;
}

bool loadOrderItems(CsvLineReader& reader, SystemState& state, std::string& error) {
    std::string line;
    if (!reader.nextLine(line)) {
        error = formatError(reader.fileName(), 1, "thiếu dòng tiêu đề");
        return false;
    }
    if (line != ORDER_ITEM_HEADER) {
        error = formatError(reader.fileName(), reader.lineNo(), "sai dòng tiêu đề");
        return false;
    }
    while (reader.nextLine(line)) {
        std::vector<std::string> cols = splitCsvLine(line);
        if (cols.size() != 3) {
            error = formatError(reader.fileName(), reader.lineNo(), "sai số cột");
            return false;
        }
        OrderItemRow item;
        item.orderId = cols[0];
        item.productId = cols[1];
        if (!parseStrictLongLong(cols[2], item.quantity)) {
            error = formatError(reader.fileName(), reader.lineNo(), "quantity không hợp lệ");
            return false;
        }
        state.items.push_back(item);
    }
    return true;
}

bool loadRecent(CsvLineReader& reader, SystemState& state, std::string& error) {
    std::string line;
    if (!reader.nextLine(line)) {
        error = formatError(reader.fileName(), 1, "thiếu dòng tiêu đề");
        return false;
    }
    std::vector<std::string> headerCols = splitCsvLine(line);
    if (headerCols.size() != 2 || headerCols[0] != "limit") {
        error = formatError(reader.fileName(), reader.lineNo(), "sai dòng tiêu đề");
        return false;
    }
    if (!parseStrictLongLong(headerCols[1], state.recentLimit)) {
        error = formatError(reader.fileName(), reader.lineNo(), "limit không hợp lệ");
        return false;
    }
    while (reader.nextLine(line)) {
        std::vector<std::string> cols = splitCsvLine(line);
        if (cols.size() != 1) {
            error = formatError(reader.fileName(), reader.lineNo(), "sai số cột");
            return false;
        }
        state.recentProductIds.push_back(cols[0]);
    }
    return true;
}

bool fileExists(const std::string& path) {
    return std::ifstream(path.c_str()).is_open();
}

const char* const FILE_NAMES[4] = {"products.csv", "orders.csv", "order_items.csv", "recent.csv"};

// Lần lưu trước bị ngắt giữa chừng thì có file .csv bị thiếu trong khi còn file .bak.
// File nào đã dời sang .bak thì lấy lại từ đó, kết quả là đủ 4 file của lần lưu cũ.
// Nếu cả 4 file .csv đều có thì .bak chỉ là rác, bỏ qua. Trả về true nếu có khôi phục.
bool recoverInterruptedSave(const std::string& dir) {
    bool missing = false;
    for (int i = 0; i < 4; ++i) missing = missing || !fileExists(joinPath(dir, FILE_NAMES[i]));
    if (!missing) return false;
    bool recovered = false;
    for (int i = 0; i < 4; ++i) {
        const std::string path = joinPath(dir, FILE_NAMES[i]);
        const std::string bak = path + ".bak";
        if (!fileExists(bak)) continue;
        std::remove(path.c_str());
        if (std::rename(bak.c_str(), path.c_str()) == 0) recovered = true;
    }
    return recovered;
}

bool writeTextFile(const std::string& path, const std::string& content, std::string& error) {
    std::ofstream out(path.c_str(), std::ios::binary | std::ios::trunc);
    if (!out.is_open()) {
        error = "không mở được file tạm: " + path;
        return false;
    }
    out.write(content.data(), static_cast<std::streamsize>(content.size()));
    out.flush();
    if (out.fail()) {
        error = "lỗi ghi file tạm: " + path;
        return false;
    }
    out.close();
    if (out.fail()) {
        error = "lỗi đóng file tạm: " + path;
        return false;
    }
    return true;
}

// Kiểm tra chuỗi không chứa ký tự phá cấu trúc CSV (dấu phẩy, xuống dòng, ký tự null).
bool isSafeCsvField(const std::string& s) {
    for (std::size_t i = 0; i < s.size(); ++i) {
        const char c = s[i];
        if (c == ',' || c == '\r' || c == '\n' || c == '\0') {
            return false;
        }
    }
    return true;
}

bool validateCsvFields(const SystemState& state, std::string& error) {
    for (std::size_t i = 0; i < state.products.size(); ++i) {
        if (!isSafeCsvField(state.products[i].id) || !isSafeCsvField(state.products[i].name)) {
            error = "dữ liệu sản phẩm chứa ký tự không hợp lệ cho CSV";
            return false;
        }
    }
    for (std::size_t i = 0; i < state.orders.size(); ++i) {
        if (!isSafeCsvField(state.orders[i].id)) {
            error = "mã đơn hàng chứa ký tự không hợp lệ cho CSV";
            return false;
        }
    }
    for (std::size_t i = 0; i < state.items.size(); ++i) {
        if (!isSafeCsvField(state.items[i].orderId) || !isSafeCsvField(state.items[i].productId)) {
            error = "dòng đơn hàng chứa ký tự không hợp lệ cho CSV";
            return false;
        }
    }
    for (std::size_t i = 0; i < state.recentProductIds.size(); ++i) {
        if (!isSafeCsvField(state.recentProductIds[i])) {
            error = "danh sách gần đây chứa ký tự không hợp lệ cho CSV";
            return false;
        }
    }
    return true;
}

}  // namespace

LoadResult loadState(const std::string& dir, SystemState& state, std::string& error) {
    const char* const* names = FILE_NAMES;
    const bool recovered = recoverInterruptedSave(dir);
    CsvLineReader r0(joinPath(dir, names[0]), names[0]);
    CsvLineReader r1(joinPath(dir, names[1]), names[1]);
    CsvLineReader r2(joinPath(dir, names[2]), names[2]);
    CsvLineReader r3(joinPath(dir, names[3]), names[3]);

    CsvLineReader* readers[4] = {&r0, &r1, &r2, &r3};
    int openCount = 0;
    int firstMissing = -1;
    for (int i = 0; i < 4; ++i) {
        if (readers[i]->isOpen()) {
            ++openCount;
        } else if (firstMissing == -1) {
            firstMissing = i;
        }
    }

    if (openCount == 0) {
        error.clear();
        return LoadResult::NoData;
    }
    if (openCount < 4) {
        error = std::string("thiếu file ") + names[firstMissing];
        return LoadResult::Failed;
    }

    SystemState tmp;
    if (!loadProducts(r0, tmp, error) ||
        !loadOrders(r1, tmp, error) ||
        !loadOrderItems(r2, tmp, error) ||
        !loadRecent(r3, tmp, error)) {
        return LoadResult::Failed;
    }

    state = tmp;
    error = recovered ? "Lần lưu trước bị ngắt giữa chừng, đã khôi phục bản lưu trước đó." : "";
    return LoadResult::Loaded;
}

bool saveState(const std::string& dir, const SystemState& state, std::string& error) {
    if (!validateCsvFields(state, error)) {
        return false;
    }
    const char* const* names = FILE_NAMES;
    std::string contents[4];

    {
        std::ostringstream oss;
        oss << PRODUCT_HEADER << "\n";
        for (std::size_t i = 0; i < state.products.size(); ++i) {
            const Product& p = state.products[i];
            oss << p.id << "," << p.name << "," << p.onHand << ","
                << p.reserved << "," << p.lastChange << "\n";
        }
        contents[0] = oss.str();
    }
    {
        std::ostringstream oss;
        oss << ORDER_HEADER << "\n";
        for (std::size_t i = 0; i < state.orders.size(); ++i) {
            const Order& o = state.orders[i];
            oss << o.id << "," << o.placedAt << "," << o.deadline << ","
                << o.urgency << "," << static_cast<int>(o.state) << "\n";
        }
        contents[1] = oss.str();
    }
    {
        std::ostringstream oss;
        oss << ORDER_ITEM_HEADER << "\n";
        for (std::size_t i = 0; i < state.items.size(); ++i) {
            const OrderItemRow& it = state.items[i];
            oss << it.orderId << "," << it.productId << "," << it.quantity << "\n";
        }
        contents[2] = oss.str();
    }
    {
        std::ostringstream oss;
        oss << "limit," << state.recentLimit << "\n";
        for (std::size_t i = 0; i < state.recentProductIds.size(); ++i) {
            oss << state.recentProductIds[i] << "\n";
        }
        contents[3] = oss.str();
    }

    std::string tmpPaths[4];
    std::string finalPaths[4];
    for (int i = 0; i < 4; ++i) {
        finalPaths[i] = joinPath(dir, names[i]);
        tmpPaths[i] = finalPaths[i] + ".tmp";
    }

    // File chỉ đọc hoặc đang bị Excel giữ thì báo ngay, chưa động vào gì.
    for (int i = 0; i < 4; ++i) {
        if (!fileExists(finalPaths[i])) continue;
        std::fstream probe(finalPaths[i].c_str(), std::ios::in | std::ios::out | std::ios::binary);
        if (!probe.is_open()) {
            error = "không ghi được " + finalPaths[i] + " (file chỉ đọc hoặc đang mở ở chương trình khác)";
            return false;
        }
    }

    for (int i = 0; i < 4; ++i) {
        if (!writeTextFile(tmpPaths[i], contents[i], error)) {
            for (int j = 0; j < i; ++j) {
                std::remove(tmpPaths[j].c_str());
            }
            return false;
        }
    }

    // Dời cả 4 file cũ sang .bak trước. File nào đang bị chương trình khác mở
    // thì dời không được: trả mọi thứ về như cũ để không trộn dữ liệu cũ và mới.
    // Xóa .bak cũ trước, để khi khôi phục mọi .bak đều thuộc cùng một lần lưu.
    std::string bakPaths[4];
    for (int i = 0; i < 4; ++i) std::remove((finalPaths[i] + ".bak").c_str());
    bool moved[4] = {false, false, false, false};
    int failed = -1;
    for (int i = 0; i < 4 && failed == -1; ++i) {
        bakPaths[i] = finalPaths[i] + ".bak";
        if (!fileExists(finalPaths[i])) continue;
        moved[i] = std::rename(finalPaths[i].c_str(), bakPaths[i].c_str()) == 0;
        if (!moved[i]) failed = i;
    }
    int placed = 0;
    while (failed == -1 && placed < 4) {
        if (std::rename(tmpPaths[placed].c_str(), finalPaths[placed].c_str()) == 0) ++placed;
        else failed = placed;
    }
    if (failed != -1) {
        for (int i = 0; i < placed; ++i) std::remove(finalPaths[i].c_str());
        for (int i = 0; i < 4; ++i) {
            std::remove(tmpPaths[i].c_str());
            if (moved[i]) std::rename(bakPaths[i].c_str(), finalPaths[i].c_str());
        }
        error = "không thay được " + finalPaths[failed] + " (file có thể đang mở ở chương trình khác)";
        return false;
    }
    for (int i = 0; i < 4; ++i) {
        if (moved[i]) std::remove(bakPaths[i].c_str());
    }

    error.clear();
    return true;
}
