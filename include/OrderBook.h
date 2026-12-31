#ifndef ORDERBOOK_H
#define ORDERBOOK_H


#include "TopOfBook.h"
#include "NormalizedMessage.h"
#include <cstdint>
#include <functional>
#include<map>
#include<unordered_map>

class OrderBook {
    public:
    
        void New(uint64_t order_id, uint64_t size, int64_t price, int8_t side);
        void Cancel(uint64_t order_id, uint64_t size, int64_t price, int8_t side);
        void Delete(uint64_t order_id, uint64_t size, int64_t price, int8_t side);
        void Execute(uint64_t order_id, uint64_t size, int64_t price, int8_t side);
        void Replace(uint64_t old_id, uint64_t new_id, uint64_t size, int64_t price);
        void seed(const TopOfBook& snap);

       
        size_t unknown_id_hits() const {return unknown_id_hits_;}
        void set_tolerate_unknown(bool t) { tolerate_unknown = t;}

    
        TopOfBook top(int lvl) const;
        
        size_t   live_orders()      const { return orders_.size(); }
        size_t   peak_live_orders() const { return peak_live_orders_; }
        uint64_t shares_added()     const { return shares_added_; }
        uint64_t shares_removed()   const { return shares_removed_; }

        uint64_t level_shares() const;
        uint64_t order_shares() const;

        bool lookUp(uint64_t id, RestingOrder& out);





    private:
        
        void remove_from_level(int64_t price, uint64_t size, int8_t side);

        
        std::map<int64_t, uint64_t, std::greater<int64_t>>  bids_;
        std::map<int64_t, uint64_t>                         asks_;
        std::unordered_map<uint64_t, RestingOrder>          orders_;
    
        size_t unknown_id_hits_ = 0;
        bool tolerate_unknown = false;

        size_t   peak_live_orders_ = 0;
        uint64_t shares_added_     = 0;
        uint64_t shares_removed_   = 0;
       
};






#endif