// Danh sách tối đa K sản phẩm vừa nhập hoặc xuất kho. Phục vụ R3.
// Danh sách liên kết đôi, nodes_[slot] trỏ thẳng tới nút nên touch là
// O(1) trung bình dồn (lần đầu gặp slot lớn hơn thì nodes_ phải nới chỗ, O(n)).
#ifndef RECENT_LIST_H
#define RECENT_LIST_H

#include <utility>
#include <vector>
#include "types.h"

class RecentList {
public:
    // Chặn slot quá lớn để dữ liệu lỗi không làm nodes_ xin bộ nhớ vô hạn.
    static const int kMaxSlot = 2000000;

    explicit RecentList(int limit = DEFAULT_RECENT_LIMIT)
        : head_(nullptr), tail_(nullptr), size_(0), limit_(limit < 1 ? 1 : limit) {}

    ~RecentList() {
        while (size_ > 0) dropOldest();
    }

    RecentList(const RecentList&) = delete;
    RecentList& operator=(const RecentList&) = delete;

    // Đưa sản phẩm lên đầu; nếu vượt K thì bỏ mục cũ nhất.
    // Trả về false (và không đổi gì) nếu slot nằm ngoài [0, kMaxSlot).
    bool touch(int slot) {
        if (slot < 0 || slot >= kMaxSlot) return false;
        if (slot >= static_cast<int>(nodes_.size())) nodes_.resize(slot + 1, nullptr);
        Node* node = nodes_[slot];
        if (node == nullptr) {
            node = new Node(slot);
            nodes_[slot] = node;
            ++size_;
        } else {
            unlink(node);
        }
        linkFront(node);
        if (size_ > limit_) dropOldest();
        return true;
    }

    // Trả về false nếu k không dương. Giảm K thì bỏ bớt từ mục cũ nhất.
    // Tăng K thì các mục đã bị bỏ không quay lại.
    bool setLimit(int k) {
        if (k < 1) return false;
        limit_ = k;
        while (size_ > limit_) dropOldest();
        return true;
    }

    // Mới nhất đứng trước.
    std::vector<int> items() const {
        std::vector<int> result;
        for (const Node* n = head_; n != nullptr; n = n->next) result.push_back(n->slot);
        return result;
    }

    int size() const { return size_; }
    int limit() const { return limit_; }

    // Kiểm tra liên kết hai chiều, chỉ dùng trong test.
    bool isValid() const {
        int count = 0;
        const Node* previous = nullptr;
        for (const Node* n = head_; n != nullptr; n = n->next) {
            if (n->prev != previous || nodes_[n->slot] != n) return false;
            previous = n;
            if (++count > size_) return false;
        }
        return previous == tail_ && count == size_ && size_ <= limit_;
    }

    void swap(RecentList& other) {
        std::swap(head_, other.head_);
        std::swap(tail_, other.tail_);
        std::swap(size_, other.size_);
        std::swap(limit_, other.limit_);
        nodes_.swap(other.nodes_);
    }

private:
    struct Node {
        int slot;
        Node* prev;
        Node* next;
        explicit Node(int s) : slot(s), prev(nullptr), next(nullptr) {}
    };

    void linkFront(Node* node) {
        node->prev = nullptr;
        node->next = head_;
        if (head_ != nullptr) head_->prev = node;
        head_ = node;
        if (tail_ == nullptr) tail_ = node;
    }

    void unlink(Node* node) {
        if (node->prev != nullptr) node->prev->next = node->next;
        else head_ = node->next;
        if (node->next != nullptr) node->next->prev = node->prev;
        else tail_ = node->prev;
    }

    // Thứ tự 3 bước rất quan trọng: tháo nút, xóa ô trong nodes_, rồi mới delete.
    void dropOldest() {
        Node* oldest = tail_;
        unlink(oldest);
        nodes_[oldest->slot] = nullptr;
        delete oldest;
        --size_;
    }

    Node* head_;  // mới nhất
    Node* tail_;  // cũ nhất
    int size_;
    int limit_;
    std::vector<Node*> nodes_;  // theo slot sản phẩm, nullptr nếu không có trong danh sách
};

#endif
