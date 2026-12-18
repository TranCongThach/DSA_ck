// Bảng băm nối chuỗi: mã (chuỗi) -> slot (chỉ số bản ghi). Phục vụ MC1.
// Tìm và thêm: trung bình O(1), xấu nhất O(n) khi mọi khóa rơi vào một ô.
// Lần thêm nào phải băm lại thì riêng lần đó O(n), tính dồn vẫn O(1).
#ifndef HASH_TABLE_H
#define HASH_TABLE_H

#include <string>
#include <utility>
#include <vector>

typedef unsigned (*HashFunction)(const std::string&);

// FNV-1a 32 bit: trộn từng ký tự, nên SP0000001 và SP0000002 rơi vào ô khác xa nhau.
inline unsigned fnv1a(const std::string& key) {
    unsigned h = 2166136261u;
    for (std::size_t i = 0; i < key.size(); ++i) {
        h ^= static_cast<unsigned char>(key[i]);
        h *= 16777619u;
    }
    return h;
}

class HashTable {
public:
    explicit HashTable(HashFunction hash = fnv1a)
        : hash_(hash), buckets_(16, static_cast<Node*>(nullptr)), size_(0) {}

    ~HashTable() {
        for (std::size_t i = 0; i < buckets_.size(); ++i) {
            Node* node = buckets_[i];
            while (node != nullptr) {
                Node* next = node->next;
                delete node;
                node = next;
            }
        }
    }

    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    // Trả về false và không đổi gì nếu mã đã có hoặc slot âm
    // (-1 là giá trị "không tìm thấy" của find nên không được làm slot).
    bool insert(const std::string& key, int slot) {
        if (slot < 0) return false;
        if (find(key) != -1) return false;
        if ((size_ + 1) * 4 > bucketCount() * 3) rehash(buckets_.size() * 2);
        const std::size_t b = bucketOf(key, buckets_.size());
        buckets_[b] = new Node(key, slot, buckets_[b]);
        ++size_;
        return true;
    }

    // Trả về -1 nếu không có mã.
    int find(const std::string& key) const {
        const Node* node = buckets_[bucketOf(key, buckets_.size())];
        while (node != nullptr) {
            if (node->key == key) return node->slot;
            node = node->next;
        }
        return -1;
    }

    int size() const { return size_; }
    int bucketCount() const { return static_cast<int>(buckets_.size()); }

    // Độ dài chuỗi dài nhất, dùng để quan sát mức suy giảm.
    int longestChain() const {
        int longest = 0;
        for (std::size_t i = 0; i < buckets_.size(); ++i) {
            int length = 0;
            for (const Node* n = buckets_[i]; n != nullptr; n = n->next) ++length;
            if (length > longest) longest = length;
        }
        return longest;
    }

    void swap(HashTable& other) {
        std::swap(hash_, other.hash_);
        buckets_.swap(other.buckets_);
        std::swap(size_, other.size_);
    }

private:
    struct Node {
        std::string key;
        int slot;
        Node* next;
        Node(const std::string& k, int s, Node* n) : key(k), slot(s), next(n) {}
    };

    std::size_t bucketOf(const std::string& key, std::size_t count) const {
        return hash_(key) % count;
    }

    // Số ô đổi thì ô của từng khóa cũng đổi, nên phải xếp lại mọi nút.
    // Nút được nối lại chứ không sao chép.
    void rehash(std::size_t newCount) {
        std::vector<Node*> fresh(newCount, static_cast<Node*>(nullptr));
        for (std::size_t i = 0; i < buckets_.size(); ++i) {
            Node* node = buckets_[i];
            while (node != nullptr) {
                Node* next = node->next;
                const std::size_t b = bucketOf(node->key, newCount);
                node->next = fresh[b];
                fresh[b] = node;
                node = next;
            }
        }
        buckets_.swap(fresh);
    }

    HashFunction hash_;
    std::vector<Node*> buckets_;
    int size_;
};

#endif
