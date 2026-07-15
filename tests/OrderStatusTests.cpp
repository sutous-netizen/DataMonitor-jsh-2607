#include <gtest/gtest.h>
#include "../src/Model/OrderStatus.h"

// ParseOrderStatus / ToString 매핑과 왕복 변환을 검증한다.

TEST(OrderStatusTest, ParsesAllKnownStatuses)
{
    EXPECT_EQ(ParseOrderStatus("RESERVED"), OrderStatus::RESERVED);
    EXPECT_EQ(ParseOrderStatus("REJECTED"), OrderStatus::REJECTED);
    EXPECT_EQ(ParseOrderStatus("PRODUCING"), OrderStatus::PRODUCING);
    EXPECT_EQ(ParseOrderStatus("CONFIRMED"), OrderStatus::CONFIRMED);
    EXPECT_EQ(ParseOrderStatus("RELEASE"), OrderStatus::RELEASE);
}

TEST(OrderStatusTest, UnknownOrEmptyTextMapsToUnknown)
{
    EXPECT_EQ(ParseOrderStatus("SOMETHING_ELSE"), OrderStatus::UNKNOWN);
    EXPECT_EQ(ParseOrderStatus(""), OrderStatus::UNKNOWN);
    EXPECT_EQ(ParseOrderStatus("reserved"), OrderStatus::UNKNOWN); // 대소문자 구분
}

TEST(OrderStatusTest, ToStringRoundTripsForAllParsableValues)
{
    const OrderStatus all[] = {
        OrderStatus::RESERVED, OrderStatus::REJECTED, OrderStatus::PRODUCING,
        OrderStatus::CONFIRMED, OrderStatus::RELEASE,
    };
    for (auto status : all)
    {
        EXPECT_EQ(ParseOrderStatus(ToString(status)), status);
    }
}

TEST(OrderStatusTest, ToStringOfUnknownReturnsUnknownLabel)
{
    EXPECT_EQ(ToString(OrderStatus::UNKNOWN), "UNKNOWN");
}
