// Sinh dữ liệu giả lập cho đo hiệu năng và demo.
#ifndef DATA_GEN_H
#define DATA_GEN_H

#include "../src/core/types.h"

// productCount sản phẩm và orderCount đơn, tất cả đơn ở trạng thái Pending.
// Cùng seed cho ra cùng dữ liệu. Product::reserved bằng đúng tổng số lượng trong các đơn.
SystemState makeState(int productCount, int orderCount, unsigned seed);

// Mã theo số thứ tự bắt đầu từ 1: SP0000001, DH0000001.
std::string productCode(int number);
std::string orderCode(int number);

#endif
