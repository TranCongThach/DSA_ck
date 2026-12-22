// Tiến trình con của web.py. Một lệnh mỗi dòng, các trường phân cách
// bằng tab. Engine đã loại ký tự điều khiển trong mã và tên khi nhập.
#include <iostream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include "../core/engine.h"
#include "../core/pending_order_ids.h"
#include "../storage/csv_storage.h"

namespace {
using namespace std;
const string dir = "data/run/web";

bool load(Engine& engine, const string& path, string& error) {
    SystemState state;
    return loadState(path, state, error) == LoadResult::Loaded && engine.importState(state, error);
}

void printState(const Engine& e) {
    const SystemState s = e.exportState();
    const Order* next = e.nextOrder();
    cout << "{\"next\":" << quoted(next ? next->id : string())
         << ",\"limit\":" << e.recentLimit() << ",\"queue\":[";
    bool first = true;
    for (const string& id : pendingOrderIds(s)) {
        cout << (first ? "" : ",") << quoted(id);
        first = false;
    }
    cout << "],\"recent\":[";
    first = true;
    for (const Product* p : e.recentProducts()) {
        cout << (first ? "" : ",") << quoted(p->id);
        first = false;
    }
    cout << "],\"products\":[";
    first = true;
    for (const Product& p : s.products) {
        cout << (first ? "" : ",") << "{\"id\":" << quoted(p.id)
             << ",\"name\":" << quoted(p.name) << ",\"stock\":" << p.onHand
             << ",\"reserved\":" << p.reserved << ",\"available\":" << p.available()
             << ",\"changed\":" << p.lastChange << "}";
        first = false;
    }
    cout << "],\"orders\":[";
    first = true;
    for (const Order& o : s.orders) {
        cout << (first ? "" : ",") << "{\"id\":" << quoted(o.id)
             << ",\"placed\":" << o.placedAt << ",\"deadline\":" << o.deadline
             << ",\"urgency\":" << o.urgency << ",\"state\":" << static_cast<int>(o.state)
             << ",\"lines\":[";
        bool start = true;
        for (const OrderLine& line : e.findOrder(o.id)->lines) {
            cout << (start ? "" : ",") << "{\"id\":" << quoted(line.productId)
                 << ",\"qty\":" << line.quantity << "}";
            start = false;
        }
        cout << "]}";
        first = false;
    }
    cout << "]}" << endl;
}

long long number(const string& s) {
    if (s.empty() || s.find_first_not_of("0123456789") != string::npos) {
        throw invalid_argument("number");
    }
    return stoll(s);
}

int level(const string& s) {
    const auto value = number(s);
    return value > MAX_URGENCY ? 0 : static_cast<int>(value);
}

Status change(Engine& e, const vector<string>& a) {
    const string& op = a[0];
    if (op == "add" && a.size() == 3) return e.addProduct(a[1], a[2]);
    if (op == "restock" && a.size() == 4) return e.restock(a[1], number(a[2]), number(a[3]));
    if (op == "priority" && a.size() == 3) return e.changeUrgency(a[1], level(a[2]));
    if (op == "ship" && a.size() == 3) return e.shipOrder(a[1], number(a[2]));
    if (op == "retry" && a.size() == 2) return e.retryOrder(a[1]);
    if (op == "cancel" && a.size() == 2) return e.cancelOrder(a[1]);
    if (op == "limit" && a.size() == 2) return e.setRecentLimit(number(a[1]));
    if (op == "place" && a.size() >= 7 && a.size() % 2 == 1) {
        vector<OrderLine> lines;
        for (size_t i = 5; i < a.size(); i += 2) lines.push_back({a[i], number(a[i + 1])});
        return e.placeOrder(a[1], lines, number(a[2]), number(a[3]), level(a[4]));
    }
    return Status::InvalidInput;
}

void run(Engine& e, const vector<string>& a) {
    if (a.empty()) throw invalid_argument("command");
    if (a[0] == "state") return printState(e);
    if (a[0] == "lookup" && a.size() == 2) {
        cout << "{\"product\":" << (e.findProduct(a[1]) ? "true" : "false")
             << ",\"order\":" << (e.findOrder(a[1]) ? "true" : "false") << "}" << endl;
        return;
    }
    string error;
    if (a[0] == "reset" && a.size() == 1) {
        if (!load(e, "data/mau", error)) {
            cout << R"({"error":"Không nạp được dữ liệu mẫu."})" << endl;
            return;
        }
    } else {
        switch (change(e, a)) {
            case Status::Ok: break;
            case Status::Duplicate: cout << R"({"error":"Mã đã tồn tại."})" << endl; return;
            case Status::NotFound: cout << R"({"error":"Không tìm thấy mã."})" << endl; return;
            case Status::NotAllowed:
                cout << (a[0] == "retry" ? R"({"error":"Đơn chưa đủ hàng hoặc không còn chờ hàng."})"
                                         : R"({"error":"Trạng thái hiện tại không cho phép thao tác này."})") << endl;
                return;
            case Status::InvalidInput: throw invalid_argument("input");
        }
    }
    if (!saveState(dir, e.exportState(), error)) {
        cerr << error << endl;
        if (!load(e, dir, error)) throw runtime_error("Không thể khôi phục dữ liệu.");
        cout << R"({"error":"Không lưu được CSV. Hãy kiểm tra quyền ghi hoặc đóng tệp đang mở."})" << endl;
        return;
    }
    printState(e);
}
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    Engine engine;
    string error, line;
    if (!load(engine, dir, error)) {
        cerr << "Lỗi nạp kho web: " << error << endl;
        return 1;
    }
    cout << "READY" << endl;
    while (getline(cin, line)) {
        istringstream input(line);
        vector<string> args;
        string field;
        while (getline(input, field, '\t')) args.push_back(field);
        try {
            run(engine, args);
        } catch (const logic_error&) {
            cout << R"({"error":"Kiểm tra lại mã, số lượng và thời gian. Không dùng dấu phẩy trong mã hoặc tên."})" << endl;
        } catch (const runtime_error& err) {
            cerr << err.what() << endl;
            return 1;
        }
    }
}
