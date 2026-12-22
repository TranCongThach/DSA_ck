// Heap nhị phân có lưu vị trí. Phục vụ MC2, R1, R2.
// n là số đơn trong heap, s là số ô của bảng vị trí.
// top O(1); remove, update O(log n) xấu nhất; build O(n + s).
// push vun lên O(log n), riêng lần nới hai mảng có thể tốn O(n + s).
// position_[slot] cho biết đơn đang ở đâu trong heap, nhờ đó xóa hoặc đổi
// một đơn bất kỳ mà không phải quét.
#ifndef INDEXED_HEAP_H
#define INDEXED_HEAP_H

#include <climits>
#include <string>
#include <utility>
#include <vector>
#include "types.h"

struct PriorityKey {
    int urgency;
    Time deadline;
    Time placedAt;
    std::string orderId;
};

// a có được xử lý trước b không? Chỉ xét tiêu chí sau khi tiêu chí trước bằng nhau.
inline bool before(const PriorityKey& a, const PriorityKey& b) {
    if (a.urgency != b.urgency) return a.urgency > b.urgency;
    if (a.deadline != b.deadline) return a.deadline < b.deadline;
    if (a.placedAt != b.placedAt) return a.placedAt < b.placedAt;
    return a.orderId < b.orderId;
}

struct HeapItem {
    int slot;
    PriorityKey key;
};

class IndexedHeap {
public:
    int size() const { return static_cast<int>(items_.size()); }

    // Slot của đơn ưu tiên nhất, -1 nếu rỗng.
    int top() const { return items_.empty() ? -1 : items_[0].slot; }

    bool contains(int slot) const {
        return slot >= 0 && slot < static_cast<int>(position_.size()) && position_[slot] != -1;
    }

    bool push(int slot, const PriorityKey& key) {
        if (!validSlot(slot) || contains(slot)) return false;
        if (slot >= static_cast<int>(position_.size())) position_.resize(slot + 1, -1);
        items_.push_back(HeapItem{slot, key});
        position_[slot] = size() - 1;
        siftUp(size() - 1);
        return true;
    }

    bool remove(int slot) {
        if (!contains(slot)) return false;
        const int i = position_[slot];
        const int last = size() - 1;
        swapItems(i, last);
        items_.pop_back();
        position_[slot] = -1;
        if (i < last) restore(i);
        return true;
    }

    bool update(int slot, const PriorityKey& newKey) {
        if (!contains(slot)) return false;
        const int i = position_[slot];
        items_[i].key = newKey;
        restore(i);
        return true;
    }

    // Nếu có slot không hợp lệ hoặc trùng, trả về false và giữ nguyên heap cũ.
    bool build(const std::vector<HeapItem>& items) {
        // Slot là chỉ số trong toàn bộ đơn hàng. Cấp bảng một lần theo slot lớn nhất.
        int maxSlot = -1;
        for (const HeapItem& item : items) {
            if (!validSlot(item.slot)) return false;
            if (item.slot > maxSlot) maxSlot = item.slot;
        }
        std::vector<int> position(maxSlot + 1, -1);
        for (std::size_t i = 0; i < items.size(); ++i) {
            const int slot = items[i].slot;
            if (position[slot] != -1) return false;
            position[slot] = static_cast<int>(i);
        }
        items_ = items;
        position_.swap(position);
        // Lá đã là heap một phần tử, nên bắt đầu từ nút trong cuối cùng.
        for (int i = size() / 2 - 1; i >= 0; --i) siftDown(i);
        return true;
    }

    // Kiểm tra bất biến, chỉ dùng trong test.
    bool isValid() const {
        int placed = 0;
        for (std::size_t s = 0; s < position_.size(); ++s) {
            if (position_[s] == -1) continue;
            ++placed;
            if (position_[s] >= size() || items_[position_[s]].slot != static_cast<int>(s)) return false;
        }
        if (placed != size()) return false;
        for (int i = 1; i < size(); ++i) {
            if (before(items_[i].key, items_[(i - 1) / 2].key)) return false;
        }
        return true;
    }

    void swap(IndexedHeap& other) {
        items_.swap(other.items_);
        position_.swap(other.position_);
    }

private:
    // Bảng cần slot + 1 ô và các chỉ số trong heap dùng int.
    bool validSlot(int slot) const {
        return slot >= 0 && slot < INT_MAX && static_cast<std::size_t>(slot) < position_.max_size();
    }

    void swapItems(int i, int j) {
        if (i == j) return;
        std::swap(items_[i], items_[j]);
        position_[items_[i].slot] = i;
        position_[items_[j].slot] = j;
    }

    void siftUp(int i) {
        while (i > 0) {
            const int parent = (i - 1) / 2;
            if (!before(items_[i].key, items_[parent].key)) break;
            swapItems(i, parent);
            i = parent;
        }
    }

    void siftDown(int i) {
        // Chỉ tính chỉ số con cho nút trong, tránh tràn 2 * i + 1 ở lá.
        while (i < size() / 2) {
            const int left = 2 * i + 1;
            const int right = left + 1;
            int best = i;
            if (before(items_[left].key, items_[best].key)) best = left;
            if (right < size() && before(items_[right].key, items_[best].key)) best = right;
            if (best == i) break;
            swapItems(i, best);
            i = best;
        }
    }

    // Phần tử ở vị trí i vừa bị thay. Nó có thể phải đi lên hoặc đi xuống,
    // nhưng không bao giờ cả hai: nếu siftUp đã dời nó đi thì phần tử thế vào i
    // là cha cũ, vốn đứng trước cả nhánh bên dưới, nên siftDown dừng ngay.
    void restore(int i) {
        siftUp(i);
        siftDown(i);
    }

    std::vector<HeapItem> items_;
    std::vector<int> position_;  // theo slot, -1 nếu không có trong heap
};

#endif
