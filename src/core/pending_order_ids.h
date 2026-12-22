#ifndef PENDING_ORDER_IDS_H
#define PENDING_ORDER_IDS_H

#include "indexed_heap.h"

// Dựng heap tạm từ dữ liệu đã xuất để đọc hết thứ tự mà không sửa Engine.
// Đơn tiếp theo của MC2 vẫn do Engine::nextOrder trả về.
inline std::vector<std::string> pendingOrderIds(const SystemState& state) {
    std::vector<HeapItem> items;
    for (const Order& order : state.orders) {
        if (order.state != OrderState::Pending) continue;
        const int slot = static_cast<int>(items.size());
        items.push_back({slot, {order.urgency, order.deadline, order.placedAt, order.id}});
    }
    IndexedHeap heap;
    heap.build(items);
    std::vector<std::string> ids;
    ids.reserve(items.size());
    while (heap.size()) {
        const int slot = heap.top();
        ids.push_back(items[slot].key.orderId);
        heap.remove(slot);
    }
    return ids;
}

#endif
