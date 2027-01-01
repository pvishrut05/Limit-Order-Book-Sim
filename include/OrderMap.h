#ifndef ORDERMAP_H
#define ORDERMAP_H

#include <bit>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

class OrderMap {
public:
    static constexpr uint32_t kNone = UINT32_MAX;

    explicit OrderMap(size_t orders){ reset(std::bit_ceil(orders < 8 ? size_t{16} : orders * 2)); }

    uint32_t find(uint64_t id) const{
        for(size_t i = home(id);; i = (i + 1) & mask_){
            const Slot& s = slots_[i];
            if(s.value == kNone || s.id == id) return s.value;
        }
    }

    bool insert(uint64_t id, uint32_t value){
        if((size_ + 1) * 2 > slots_.size()) grow();
        size_t i = home(id);
        while(slots_[i].value != kNone){
            if(slots_[i].id == id) return false;
            i = (i + 1) & mask_;
        }
        slots_[i] = {id, value};
        ++size_;
        return true;
    }

    uint32_t erase(uint64_t id){
        size_t hole = home(id);
        while(slots_[hole].id != id || slots_[hole].value == kNone){
            if(slots_[hole].value == kNone) return kNone;
            hole = (hole + 1) & mask_;
        }
        const uint32_t value = slots_[hole].value;

        for(size_t i = (hole + 1) & mask_; slots_[i].value != kNone; i = (i + 1) & mask_){
            const size_t fromHome = (i - home(slots_[i].id)) & mask_;
            const size_t fromHole = (i - hole) & mask_;
            if(fromHome >= fromHole){
                slots_[hole] = slots_[i];
                hole = i;
            }
        }
        slots_[hole].value = kNone;
        --size_;
        return value;
    }

    size_t size() const { return size_; }
    size_t capacity() const { return slots_.size(); }

private:
    struct Slot {
        uint64_t id = 0;
        uint32_t value = kNone;
    };

    //scramble the ids
    size_t home(uint64_t id) const { return (id * 0x9E3779B97F4A7C15ull) >> shift_; }

    void reset(size_t slots){
        slots_.assign(slots, Slot{});
        mask_ = slots - 1;
        shift_ = 64 - std::countr_zero(slots);
        size_ = 0;
    }

    void grow(){
        std::vector<Slot> old = std::move(slots_);
        reset(old.size() * 2);
        for(const Slot& s : old){
            if(s.value != kNone) insert(s.id, s.value);
        }
    }

    std::vector<Slot> slots_;
    size_t mask_ = 0;
    size_t size_ = 0;
    int shift_ = 0;
};

#endif
