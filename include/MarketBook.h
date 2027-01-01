#ifndef MARKETBOOK_H
#define MARKETBOOK_H

#include "LevelStore.h"
#include "NormalizedMessage.h"
#include "OrderMap.h"
#include "OrderPool.h"
#include "TopOfBook.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

class MarketBook {
public:
    explicit MarketBook(size_t orders = 1u << 17, size_t levels = 1u << 17);

    //the same as the previous version in OrderBook.cpp
    bool add(uint16_t locate, uint64_t id, uint64_t size, int64_t price, int8_t side);

    bool reduce(uint64_t id, uint64_t size);
    bool remove(uint64_t id);
    
    bool replace(uint64_t oldId, uint64_t newId, uint64_t size, int64_t price);
    
    bool apply(uint16_t locate, const NormalizedMessage& m);


    TopOfBook top(uint16_t locate, int levels) const;
    
    bool lookUp(uint64_t id, RestingOrder& out) const;
    std::optional<uint64_t> sharesAhead(uint64_t id) const;
    
    bool isNextToTrade(uint64_t id) const;
    std::vector<uint64_t> queue(uint16_t locate, int8_t side, int64_t price) const;


    size_t liveOrders() const{return ids_.size();}
    
    size_t peakOrders() const{return peakOrders_;}
    
    uint64_t rejected() const{return rejected_;}
    uint64_t sharesAdded() const{return sharesAdded_;}
    uint64_t sharesRemoved() const{return sharesRemoved_;}
    uint64_t levelShares() const;
    uint64_t orderShares() const;

    
private:
    static constexpr uint32_t kNone = OrderPool::kNone;

    struct Book {
        LevelList sides[2];
    };

    void append(uint32_t index);
    void unlink(uint32_t index);
    bool reject(){ ++rejected_; return false; }

    std::vector<Book> books_;
    OrderPool pool_;
    OrderMap ids_;
    LevelStore levels_;
    size_t peakOrders_ = 0;
    uint64_t rejected_ = 0;
    uint64_t sharesAdded_ = 0;
    uint64_t sharesRemoved_ = 0;
};

#endif
