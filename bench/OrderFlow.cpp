#include "OrderFlow.h"

#include "MsgType.h"

#include <random>

namespace {

constexpr int64_t kMid = 500000;
constexpr int64_t kTick = 100;
constexpr uint64_t kDepth = 50;

struct LiveOrder {
    uint64_t id;
    uint64_t size;
    int8_t side;
};

}

std::vector<NormalizedMessage> makeOrderFlow(size_t events, size_t restingOrders){
    std::mt19937_64 rng(42);
    std::vector<LiveOrder> live;
    std::vector<NormalizedMessage> flow;
    flow.reserve(events);
    uint64_t nextId = 1;

    auto priceFor = [&](int8_t side){
        const int64_t away = static_cast<int64_t>(1 + rng() % kDepth) * kTick;
        return side == 1 ? kMid - away : kMid + away;
    };

    auto dropOrder = [&](size_t i){
        live[i] = live.back();
        live.pop_back();
    };

    while(flow.size() < events){
        NormalizedMessage m;
        const uint64_t roll = rng() % 100;
        const bool growing = live.size() < restingOrders;

        if(live.empty() || (growing ? roll < 80 : roll < 44)){
            const int8_t side = rng() % 2 ? 1 : -1;
            m.type = static_cast<uint8_t>(MsgType::New);
            m.order_id = nextId++;
            m.size = 100 * (1 + rng() % 10);
            m.price = priceFor(side);
            m.side = side;
            live.push_back({m.order_id, m.size, side});
            flow.push_back(m);
            continue;
        }

        const size_t i = rng() % live.size();
        LiveOrder& o = live[i];
        m.order_id = o.id;
        m.price = PRICE_ABSENT;
        m.side = SIDE_ABSENT;

        const uint64_t kind = rng() % 100;
        if(kind < 80){
            m.type = static_cast<uint8_t>(MsgType::Delete);
            dropOrder(i);
        }else if(kind < 92){
            m.type = static_cast<uint8_t>(MsgType::Replace);
            m.new_order_id = nextId++;
            m.size = 100 * (1 + rng() % 10);
            m.price = priceFor(o.side);
            o.id = m.new_order_id;
            o.size = m.size;
        }else{
            m.type = static_cast<uint8_t>(kind < 98 ? MsgType::Cancel : MsgType::Execute);
            m.size = o.size > 100 ? 100 : o.size;
            o.size -= m.size;
            if(o.size == 0) dropOrder(i);
        }
        flow.push_back(m);
    }

    return flow;
}
