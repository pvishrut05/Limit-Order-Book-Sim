#ifndef LEVELSTORE_H
#define LEVELSTORE_H

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <vector>

struct PriceLevel {
    uint32_t key;
    uint32_t orders;
    uint64_t shares;
    uint32_t head;
    uint32_t tail;
};
static_assert(sizeof(PriceLevel) == 24);

struct LevelList {
    uint32_t first = 0;
    uint32_t count = 0;
    uint32_t capacity = 0;
};

class LevelStore {
public:
    explicit LevelStore(size_t levels) : cells_(levels){ free_.fill(kNone); }

    PriceLevel* data(const LevelList& list) { return cells_.data() + list.first; }

    const PriceLevel* data(const LevelList& list) const { return cells_.data() + list.first; }

    PriceLevel& insert(LevelList& list, uint32_t at){

        if(list.count == list.capacity) grow(list);
        PriceLevel* levels = data(list);
        std::copy_backward(levels + at, levels + list.count, levels + list.count + 1);
        
        ++list.count;
        return levels[at];
    }

    void erase(LevelList& list, uint32_t at){
        PriceLevel* levels = data(list);
        std::copy(levels + at + 1, levels + list.count, levels + at);
        --list.count;
    }

private:
    static constexpr uint32_t kNone = UINT32_MAX;
    static constexpr uint32_t kFirstBlock = 4;

    static size_t sizeClass(uint32_t capacity){ return static_cast<size_t>(std::countr_zero(capacity)); }

    void grow(LevelList& list){
        const uint32_t capacity = list.capacity ? list.capacity * 2 : kFirstBlock;
        const uint32_t first = allocate(capacity);
        std::copy_n(cells_.data() + list.first, list.count, cells_.data() + first);
        if(list.capacity) release(list);
        list.first = first;
        list.capacity = capacity;
    }

    uint32_t allocate(uint32_t capacity){
        uint32_t& head = free_[sizeClass(capacity)];
        if(head != kNone){
            const uint32_t block = head;
            head = cells_[block].head;
            return block;
        }
        if(used_ + capacity > cells_.size()) cells_.resize(std::max(cells_.size() * 2, used_ + capacity));
        const auto block = static_cast<uint32_t>(used_);
        used_ += capacity;
        return block;
    }

    void release(const LevelList& list){
        uint32_t& head = free_[sizeClass(list.capacity)];
        cells_[list.first].head = head;
        head = list.first;
    }

    std::vector<PriceLevel> cells_;
    std::array<uint32_t, 32> free_;
    size_t used_ = 0;
};

#endif
