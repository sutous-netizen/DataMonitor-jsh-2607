#pragma once
#include <string>
#include "OrderStatus.h"

// 주문(Order) 스냅샷
struct Order
{
    std::string orderId;
    std::string sampleId;
    std::string customerName;
    int quantity = 0;
    OrderStatus status = OrderStatus::UNKNOWN;
};
