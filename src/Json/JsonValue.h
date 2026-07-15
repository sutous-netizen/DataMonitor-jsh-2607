#pragma once
#include <string>
#include <vector>
#include <utility>

// 아주 작은 읽기 전용 JSON 파서 (POC 범위: object/array/string/number/bool/null)
class JsonValue
{
public:
    using Array = std::vector<JsonValue>;
    using Object = std::vector<std::pair<std::string, JsonValue>>;

    enum class Type { Null, Bool, Number, String, Array, Object };

    JsonValue() : type_(Type::Null) {}
    JsonValue(std::nullptr_t) : type_(Type::Null) {}
    JsonValue(bool value) : type_(Type::Bool), bool_(value) {}
    JsonValue(double value) : type_(Type::Number), number_(value) {}
    JsonValue(std::string value) : type_(Type::String), string_(std::move(value)) {}
    JsonValue(Array value) : type_(Type::Array), array_(std::move(value)) {}
    JsonValue(Object value) : type_(Type::Object), object_(std::move(value)) {}

    Type GetType() const { return type_; }

    bool AsBool() const { return bool_; }
    double AsNumber() const { return number_; }
    int AsInt() const { return static_cast<int>(number_); }
    const std::string& AsString() const { return string_; }
    const Array& AsArray() const { return array_; }
    const Object& AsObject() const { return object_; }

    // Object 필드 접근. 키가 없으면 Null 값을 반환 (예외를 던지지 않음)
    const JsonValue& Get(const std::string& key) const;

    static JsonValue Parse(const std::string& text);

private:
    Type type_;
    bool bool_ = false;
    double number_ = 0.0;
    std::string string_;
    Array array_;
    Object object_;
};
