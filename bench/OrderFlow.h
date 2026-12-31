#ifndef ORDERFLOW_H
#define ORDERFLOW_H

#include "NormalizedMessage.h"

#include <cstddef>
#include <vector>

std::vector<NormalizedMessage> makeOrderFlow(size_t events, size_t restingOrders);

#endif
