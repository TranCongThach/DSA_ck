// Điểm vào chương trình: nạp dữ liệu từ thư mục và chạy menu dòng lệnh.
#include <iostream>
#include <string>

#ifdef _WIN32
#include <direct.h>
#include <windows.h>
#endif
#include <sys/stat.h>

#include "core/engine.h"
#include "storage/csv_storage.h"
#include "ui/menu.h"

// Tạo lần lượt từng cấp thư mục. Trả về false nếu cuối cùng thư mục vẫn không có.
static bool makeDirs(const std::string& dir) {
    for (std::size_t i = 1; i <= dir.size(); ++i) {
        if (i < dir.size() && dir[i] != '/' && dir[i] != '\\') continue;
        const std::string part = dir.substr(0, i);
#ifdef _WIN32
        _mkdir(part.c_str());
#else
        mkdir(part.c_str(), 0755);
#endif
    }
    struct stat info;
    return stat(dir.c_str(), &info) == 0 && (info.st_mode & S_IFDIR) != 0;
}

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif

    std::string dataDir = (argc >= 2 && argv[1][0] != '\0') ? argv[1] : "data/run";

    Engine engine;
    SystemState state;
    std::string error;
    LoadResult res = loadState(dataDir, state, error);
    if (res == LoadResult::Failed) {
        std::cerr << "Lỗi nạp dữ liệu: " << error << "\n";
        return 1;
    }
    if (res == LoadResult::Loaded) {
        if (!error.empty()) std::cout << error << "\n";
        if (!engine.importState(state, error)) {
            std::cerr << "Dữ liệu không hợp lệ: " << error << "\n";
            return 1;
        }
    }

    if (res == LoadResult::NoData) {
        if (!makeDirs(dataDir)) {
            std::cerr << "Không tạo được thư mục dữ liệu " << dataDir << "\n";
            return 1;
        }
        std::cout << "Chưa có dữ liệu trong " << dataDir << ", bắt đầu với kho rỗng.\n";
    }

    runMenu(engine, dataDir, std::cin, std::cout);
    return 0;
}
