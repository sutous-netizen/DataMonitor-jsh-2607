#include <gtest/gtest.h>
#include "../src/Json/JsonValue.h"

// 객체/배열/문자열/숫자/불리언/널 파싱과 Get() 조회 동작을 검증한다.

TEST(JsonValueTest, ParsesEmptyObjectAndArray)
{
    JsonValue obj = JsonValue::Parse("{}");
    EXPECT_EQ(obj.GetType(), JsonValue::Type::Object);
    EXPECT_TRUE(obj.AsObject().empty());

    JsonValue arr = JsonValue::Parse("[]");
    EXPECT_EQ(arr.GetType(), JsonValue::Type::Array);
    EXPECT_TRUE(arr.AsArray().empty());
}

TEST(JsonValueTest, ParsesFlatObjectFields)
{
    JsonValue value = JsonValue::Parse(
        R"({"id":"S-001","stock":480,"yieldRate":0.92,"active":true,"note":null})");

    EXPECT_EQ(value.Get("id").AsString(), "S-001");
    EXPECT_EQ(value.Get("stock").AsInt(), 480);
    EXPECT_DOUBLE_EQ(value.Get("yieldRate").AsNumber(), 0.92);
    EXPECT_TRUE(value.Get("active").AsBool());
    EXPECT_EQ(value.Get("note").GetType(), JsonValue::Type::Null);
}

TEST(JsonValueTest, GetOnMissingKeyReturnsNullWithoutThrowing)
{
    JsonValue value = JsonValue::Parse(R"({"id":"S-001"})");
    EXPECT_EQ(value.Get("missing").GetType(), JsonValue::Type::Null);
}

TEST(JsonValueTest, GetOnNonObjectReturnsNull)
{
    JsonValue value = JsonValue::Parse("42");
    EXPECT_EQ(value.Get("anything").GetType(), JsonValue::Type::Null);
}

TEST(JsonValueTest, ParsesNestedArrayOfObjects)
{
    JsonValue value = JsonValue::Parse(
        R"([{"id":"S-001","stock":10},{"id":"S-002","stock":20}])");

    ASSERT_EQ(value.AsArray().size(), 2u);
    EXPECT_EQ(value.AsArray()[0].Get("id").AsString(), "S-001");
    EXPECT_EQ(value.AsArray()[1].Get("stock").AsInt(), 20);
}

TEST(JsonValueTest, ParsesNegativeAndExponentNumbers)
{
    EXPECT_DOUBLE_EQ(JsonValue::Parse("-12.5").AsNumber(), -12.5);
    EXPECT_DOUBLE_EQ(JsonValue::Parse("1.5e2").AsNumber(), 150.0);
    EXPECT_DOUBLE_EQ(JsonValue::Parse("2E-1").AsNumber(), 0.2);
}

TEST(JsonValueTest, ParsesEscapedStringCharacters)
{
    JsonValue value = JsonValue::Parse(R"("line1\nline2\t\"quoted\"")");
    EXPECT_EQ(value.AsString(), "line1\nline2\t\"quoted\"");
}

TEST(JsonValueTest, ParsesKoreanUtf8Strings)
{
    JsonValue value = JsonValue::Parse(R"({"name":"실리콘 웨이퍼-8인치"})");
    EXPECT_EQ(value.Get("name").AsString(), "실리콘 웨이퍼-8인치");
}
