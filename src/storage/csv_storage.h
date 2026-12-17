// Tầng lưu trữ: chỉ đọc và ghi CSV, không trả lời truy vấn.
#ifndef CSV_STORAGE_H
#define CSV_STORAGE_H

#include <string>
#include "../core/types.h"

enum class LoadResult { Loaded, NoData, Failed };

// Đọc 4 file trong dir vào state. NoData: không có file nào.
// Failed: thiếu một phần file hoặc sai định dạng, error ghi "tên_file:dòng: lý do".
// Chỉ ghi vào state khi trả về Loaded. Khi Loaded mà error khác rỗng: lần lưu trước
// bị ngắt giữa chừng và hàm vừa khôi phục lại 4 file cũ.
LoadResult loadState(const std::string& dir, SystemState& state, std::string& error);

// Ghi cả 4 file tạm trước rồi mới thay file cũ. Nếu có file không thay được thì
// trả lại cả 4 file cũ. Thư mục dir phải có sẵn.
bool saveState(const std::string& dir, const SystemState& state, std::string& error);

#endif
