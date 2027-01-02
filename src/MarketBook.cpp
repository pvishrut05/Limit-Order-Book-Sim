#include "MarketBook.h"

#include "MsgType.h"

#include <algorithm>

namespace {

constexpr uint8_t kBid = 0;
constexpr uint8_t kAsk = 1;
constexpr uint32_t kLinearScan = 16;

uint8_t sideIndex(int8_t side){ return side == 1 ? kBid : kAsk; }

uint32_t toKey(uint32_t price, uint8_t side){ return side == kBid ? price : ~price; }

int64_t toPrice(uint32_t key, uint8_t side){ return side == kBid ? key : ~key; }

bool fits(int64_t v){ return v >= 0 && v <= UINT32_MAX; }

uint32_t upperBound(const PriceLevel* levels, uint32_t count, uint32_t key){
    const uint32_t stop = count > kLinearScan ? count - kLinearScan : 0;
    uint32_t i = count;
    while(i > stop && levels[i - 1].key > key) --i;
    if(i > stop || stop == 0) return i;

    const auto* it = std::upper_bound(levels, levels + stop, key,
        [](uint32_t k, const PriceLevel& l){ return k < l.key; });
    return static_cast<uint32_t>(it - levels);
}

}

MarketBook::MarketBook(size_t orders, size_t levels)
    : books_(1u << 16), pool_(orders), ids_(orders), levels_(levels) {}

void MarketBook::append(uint32_t index){
    Order& o = pool_[index];
    LevelList& list = books_[o.locate].sides[o.side];
    const uint32_t at = upperBound(levels_.data(list), list.count, o.key);

    o.next = kNone;
    if(at > 0){
        PriceLevel& level = levels_.data(list)[at - 1];
        if(level.key == o.key){
            o.prev = level.tail;
            pool_[level.tail].next = index;
            level.tail = index;
            level.shares += o.size;
            ++level.orders;
            return;
        }
    }

    o.prev = kNone;
    levels_.insert(list, at) = {o.key, 1, o.size, index, index};
}

void MarketBook::unlink(uint32_t index){
    const Order& o = pool_[index];
    LevelList& list = books_[o.locate].sides[o.side];
    const uint32_t at = upperBound(levels_.data(list), list.count, o.key) - 1;
    PriceLevel& level = levels_.data(list)[at];

    if(level.orders == 1){
        levels_.erase(list, at);
        return;
    }

    level.shares -= o.size;
    --level.orders;
    if(o.prev == kNone) level.head = o.next;
    else pool_[o.prev].next = o.next;
    if(o.next == kNone) level.tail = o.prev;
    else pool_[o.next].prev = o.prev;
}

bool MarketBook::add(uint16_t locate, uint64_t id, uint64_t size, int64_t price, int8_t side){
    if(size == 0 || size > UINT32_MAX || !fits(price) || (side != 1 && side != -1)) return reject();

    const uint32_t index = pool_.acquire();
    if(!ids_.insert(id, index)){
        pool_.release(index);
        return reject();
    }

    Order& o = pool_[index];
    o.id = id;
    o.side = sideIndex(side);
    o.key = toKey(static_cast<uint32_t>(price), o.side);
    o.size = static_cast<uint32_t>(size);
    o.locate = locate;
    append(index);

    sharesAdded_ += size;
    peakOrders_ = std::max(peakOrders_, ids_.size());
    return true;


}

bool MarketBook::reduce(uint64_t id, uint64_t size){
    const uint32_t index = ids_.find(id);
    if(index == kNone) return reject();

    Order& o = pool_[index];
    if(size > o.size) return reject();
    if(size == o.size) return remove(id);

    LevelList& list = books_[o.locate].sides[o.side];
    const uint32_t at = upperBound(levels_.data(list), list.count, o.key) - 1;
    levels_.data(list)[at].shares -= size;
    o.size -= static_cast<uint32_t>(size);
    sharesRemoved_ += size;
    return true;

}

bool MarketBook::remove(uint64_t id){
    const uint32_t index = ids_.erase(id);
    if(index == kNone) return reject();

    sharesRemoved_ += pool_[index].size;
    unlink(index);
    pool_.release(index);
    return true;
}

bool MarketBook::replace(uint64_t oldId, uint64_t newId, uint64_t size, int64_t price){
    if(size == 0 || size > UINT32_MAX || !fits(price)) return reject();


    const uint32_t index = ids_.find(oldId);
    if(index == kNone) return reject();
    
    if(!ids_.insert(newId, index)) return reject();
    ids_.erase(oldId);

    unlink(index);
    Order& o = pool_[index];
    sharesRemoved_ += o.size;
    sharesAdded_ += size;
    o.id = newId;
    o.key = toKey(static_cast<uint32_t>(price), o.side);
    o.size = static_cast<uint32_t>(size);
    append(index);
    return true;
}

bool MarketBook::apply(uint16_t locate, const NormalizedMessage& m){
    switch(static_cast<MsgType>(m.type)){
        case MsgType::New:     return add(locate, m.order_id, m.size, m.price, m.side);
        case MsgType::Cancel:
        case MsgType::Execute: return reduce(m.order_id, m.size);
        case MsgType::Delete:  return remove(m.order_id);
        case MsgType::Replace: return replace(m.order_id, m.new_order_id, m.size, m.price);
        case MsgType::Hidden:
        case MsgType::Cross:
        case MsgType::Halt:    return true;
    }
    return reject();
}

TopOfBook MarketBook::top(uint16_t locate, int levels) const{
    TopOfBook t{};
    const int want = std::clamp(levels, 0, 10);

    auto copySide = [&](uint8_t side, Level* out){
        const LevelList& list = books_[locate].sides[side];
        const PriceLevel* best = levels_.data(list) + list.count;
        const int n = static_cast<int>(std::min<uint32_t>(list.count, static_cast<uint32_t>(want)));
        for(int i = 0; i < n; ++i){
            --best;
            out[i] = {toPrice(best->key, side), best->shares};
        }
        return static_cast<uint8_t>(n);
    };

    t.n_bid = copySide(kBid, t.bid);
    t.n_ask = copySide(kAsk, t.ask);
    return t;
}

bool MarketBook::lookUp(uint64_t id, RestingOrder& out) const{
    const uint32_t index = ids_.find(id);
    if(index == kNone) return false;

    const Order& o = pool_[index];
    out.price_e4 = toPrice(o.key, o.side);
    out.size = o.size;
    out.side = o.side == kBid ? 1 : -1;
    return true;
}

std::optional<uint64_t> MarketBook::sharesAhead(uint64_t id) const{
    const uint32_t index = ids_.find(id);
    if(index == kNone) return std::nullopt;

    uint64_t ahead = 0;
    for(uint32_t i = pool_[index].prev; i != kNone; i = pool_[i].prev) ahead += pool_[i].size;
    return ahead;
}

bool MarketBook::isNextToTrade(uint64_t id) const{
    const uint32_t index = ids_.find(id);
    if(index == kNone) return false;

    const Order& o = pool_[index];
    const LevelList& list = books_[o.locate].sides[o.side];
    return levels_.data(list)[list.count - 1].head == index;
}

std::vector<uint64_t> MarketBook::queue(uint16_t locate, int8_t side, int64_t price) const{
    std::vector<uint64_t> ids;
    if(!fits(price)) return ids;

    const uint8_t s = sideIndex(side);
    const uint32_t key = toKey(static_cast<uint32_t>(price), s);
    const LevelList& list = books_[locate].sides[s];
    const uint32_t at = upperBound(levels_.data(list), list.count, key);
    if(at == 0 || levels_.data(list)[at - 1].key != key) return ids;

    for(uint32_t i = levels_.data(list)[at - 1].head; i != kNone; i = pool_[i].next) ids.push_back(pool_[i].id);
    return ids;
}

uint64_t MarketBook::levelShares() const{
    uint64_t total = 0;
    for(const Book& b : books_){
        for(const LevelList& list : b.sides){
            for(uint32_t i = 0; i < list.count; ++i) total += levels_.data(list)[i].shares;
        }
    }
    return total;
}

uint64_t MarketBook::orderShares() const{
    uint64_t total = 0;
    for(const Book& b : books_){
        for(const LevelList& list : b.sides){
            for(uint32_t l = 0; l < list.count; ++l){
                for(uint32_t i = levels_.data(list)[l].head; i != kNone; i = pool_[i].next) total += pool_[i].size;
            }
        }
    }
    return total;
}
