// Tầng giao diện: đọc lệnh, gọi Engine, in kết quả.
#ifndef MENU_H
#define MENU_H

#include <iosfwd>
#include <string>
#include "../core/engine.h"

// Chạy đến khi người dùng chọn thoát hoặc hết input.
// Hàm nhận stream để test được mà không cần bàn phím.
void runMenu(Engine& engine, const std::string& dataDir, std::istream& in, std::ostream& out);

#endif
