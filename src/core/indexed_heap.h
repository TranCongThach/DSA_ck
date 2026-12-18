// Heap nhị phân có lưu vị trí. Phục vụ MC2, R1, R2.
// top O(1); remove, update O(log n) xấu nhất; build O(n); topK O(k log k).
// push O(log n) trung bình dồn: lâu lâu vector phải nới chỗ, riêng lần đó là O(n).
// position_[slot] cho biết đơn đang ở đâu trong heap, nhờ đó xóa hoặc đổi
// một đơn bất kỳ mà không phải quét.
#ifndef INDEXED_HEAP_H
#define INDEXED_HEAP_H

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

// Tiêu chí đã phân định a và b: 1 mức khẩn cấp, 2 hạn giao, 3 giờ đặt, 4 mã đơn.
// Trả về 0 nếu hai khóa bằng nhau. Dùng để giải thích vì sao một đơn đi trước.
inline int decidingCriterion(const PriorityKey& a, const PriorityKey& b) {
    if (a.urgency != b.urgency) return 1;
    if (a.deadline != b.deadline) return 2;
    if (a.placedAt != b.placedAt) return 3;
    if (a.orderId != b.orderId) return 4;
    return 0;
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

    // Slot ở vị trí i của mảng heap, -1 nếu ngoài phạm vi. Dùng để in cây khi demo.
    int slotAt(int i) const { return i >= 0 && i < size() ? items_[i].slot : -1; }

    // Tối đa k slot đứng đầu, đúng thứ tự xử lý, không làm đổi heap. O(k log k).
    // Đơn đứng thứ j+1 luôn là con của một đơn trong j đơn đã lấy, nên chỉ cần
    // xét các con đó. Ứng viên được giữ trong một heap phụ chứa vị trí của items_;
    // heap phụ có nhiều nhất k + 1 phần tử nên không phụ thuộc n.
    std::vector<int> topK(int k) const {
        std::vector<int> result;
        if (k <= 0 || items_.empty()) return result;
        std::vector<int> cand(1, 0);
        while (!cand.empty() && static_cast<int>(result.size()) < k) {
            const int i = cand[0];
            result.push_back(items_[i].slot);
            cand[0] = cand.back();
            cand.pop_back();
            candDown(cand, 0);
            for (int c = 2 * i + 1; c <= 2 * i + 2 && c < size(); ++c) {
                cand.push_back(c);
                candUp(cand, static_cast<int>(cand.size()) - 1);
            }
        }
        return result;
    }

    bool contains(int slot) const {
        return slot >= 0 && slot < static_cast<int>(position_.size()) && position_[slot] != -1;
    }

    bool push(int slot, const PriorityKey& key) {
        if (slot < 0 || contains(slot)) return false;
        if (slot >= static_cast<int>(position_.size())) position_.resize(slot + 1, -1);
        HeapItem item;
        item.slot = slot;
        item.key = key;
        items_.push_back(item);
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

    // Thay toàn bộ nội dung. Trả về false và giữ nguyên heap cũ nếu có slot âm hoặc trùng.
    bool build(const std::vector<HeapItem>& items) {
        std::vector<int> position;
        for (std::size_t i = 0; i < items.size(); ++i) {
            const int slot = items[i].slot;
            if (slot < 0) return false;
            if (slot >= static_cast<int>(position.size())) position.resize(slot + 1, -1);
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
    // Vun lên, vun xuống trong heap phụ của topK. cand chứa vị trí trong items_.
    bool candBefore(const std::vector<int>& cand, int a, int b) const {
        return before(items_[cand[a]].key, items_[cand[b]].key);
    }

    void candUp(std::vector<int>& cand, int i) const {
        while (i > 0 && candBefore(cand, i, (i - 1) / 2)) {
            std::swap(cand[i], cand[(i - 1) / 2]);
            i = (i - 1) / 2;
        }
    }

    void candDown(std::vector<int>& cand, int i) const {
        const int n = static_cast<int>(cand.size());
        while (true) {
            int best = i;
            const int left = 2 * i + 1;
            if (left < n && candBefore(cand, left, best)) best = left;
            if (left + 1 < n && candBefore(cand, left + 1, best)) best = left + 1;
            if (best == i) return;
            std::swap(cand[i], cand[best]);
            i = best;
        }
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
        while (true) {
            const int left = 2 * i + 1;
            const int right = left + 1;
            int best = i;
            if (left < size() && before(items_[left].key, items_[best].key)) best = left;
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
