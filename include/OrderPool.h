#ifndef ORDERPOOL_H
#define ORDERPOOL_H

#include <cstddef>
#include <cstdint>
#include <vector>

struct Order {
    uint64_t id;
    uint32_t key;
    uint32_t size;
    uint32_t prev;
    uint32_t next;
    uint16_t locate;
    uint8_t side;
};
static_assert(sizeof(Order) == 32);

class OrderPool {
public:

    static constexpr uint32_t kNone = UINT32_MAX;

    explicit OrderPool(size_t orders){orders_.reserve(orders);}

    Order& operator[](uint32_t i) { return orders_[i]; }
    const Order& operator[](uint32_t i) const {return orders_[i];}//may need the const

    uint32_t acquire(){
        if(free_ == kNone){
            orders_.emplace_back();
            return static_cast<uint32_t>(orders_.size() - 1);
        }
        const uint32_t i = free_;
        free_ = orders_[i].next;
        return i;
    }

    void release(uint32_t i){
        orders_[i].next = free_; //this node is the closest open freed node.
        free_ = i; //the free -> free -> free ->... so only knowing the first free is fine


    }

private:


    std::vector<Order> orders_;
    uint32_t free_ = kNone;
};

#endif
