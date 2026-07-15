#include "JsonValue.h"
#include <cctype>
#include <stdexcept>

namespace
{
    class Parser
    {
    public:
        explicit Parser(const std::string& text) : text_(text) {}

        JsonValue Parse()
        {
            SkipWhitespace();
            return ParseValue();
        }

    private:
        const std::string& text_;
        size_t pos_ = 0;

        char Peek() const { return pos_ < text_.size() ? text_[pos_] : '\0'; }
        char Next() { return text_[pos_++]; }

        void SkipWhitespace()
        {
            while (pos_ < text_.size() && std::isspace(static_cast<unsigned char>(text_[pos_])))
                ++pos_;
        }

        void Expect(char c)
        {
            if (Peek() != c)
                throw std::runtime_error(std::string("JSON parse error: '") + c + "' 문자가 필요합니다.");
            ++pos_;
        }

        JsonValue ParseValue()
        {
            SkipWhitespace();
            switch (Peek())
            {
            case '{': return ParseObject();
            case '[': return ParseArray();
            case '"': return JsonValue(ParseString());
            case 't': pos_ += 4; return JsonValue(true);
            case 'f': pos_ += 5; return JsonValue(false);
            case 'n': pos_ += 4; return JsonValue(nullptr);
            default: return ParseNumber();
            }
        }

        JsonValue ParseObject()
        {
            Expect('{');
            JsonValue::Object obj;
            SkipWhitespace();
            if (Peek() == '}') { ++pos_; return JsonValue(std::move(obj)); }

            while (true)
            {
                SkipWhitespace();
                std::string key = ParseString();
                SkipWhitespace();
                Expect(':');
                JsonValue value = ParseValue();
                obj.emplace_back(std::move(key), std::move(value));

                SkipWhitespace();
                if (Peek() == ',') { ++pos_; continue; }
                break;
            }

            SkipWhitespace();
            Expect('}');
            return JsonValue(std::move(obj));
        }

        JsonValue ParseArray()
        {
            Expect('[');
            JsonValue::Array arr;
            SkipWhitespace();
            if (Peek() == ']') { ++pos_; return JsonValue(std::move(arr)); }

            while (true)
            {
                arr.push_back(ParseValue());
                SkipWhitespace();
                if (Peek() == ',') { ++pos_; continue; }
                break;
            }

            SkipWhitespace();
            Expect(']');
            return JsonValue(std::move(arr));
        }

        std::string ParseString()
        {
            Expect('"');
            std::string result;
            while (Peek() != '"')
            {
                if (pos_ >= text_.size())
                    throw std::runtime_error("JSON parse error: 문자열이 닫히지 않았습니다.");

                char c = Next();
                if (c == '\\')
                {
                    char esc = Next();
                    switch (esc)
                    {
                    case 'n': result += '\n'; break;
                    case 't': result += '\t'; break;
                    case 'r': result += '\r'; break;
                    case '"': result += '"'; break;
                    case '\\': result += '\\'; break;
                    case '/': result += '/'; break;
                    default: result += esc; break;
                    }
                }
                else
                {
                    result += c;
                }
            }
            ++pos_; // 닫는 따옴표
            return result;
        }

        JsonValue ParseNumber()
        {
            size_t start = pos_;
            if (Peek() == '-') ++pos_;
            while (std::isdigit(static_cast<unsigned char>(Peek()))) ++pos_;
            if (Peek() == '.')
            {
                ++pos_;
                while (std::isdigit(static_cast<unsigned char>(Peek()))) ++pos_;
            }
            if (Peek() == 'e' || Peek() == 'E')
            {
                ++pos_;
                if (Peek() == '+' || Peek() == '-') ++pos_;
                while (std::isdigit(static_cast<unsigned char>(Peek()))) ++pos_;
            }

            if (pos_ == start)
                throw std::runtime_error("JSON parse error: 숫자를 해석할 수 없습니다.");

            return JsonValue(std::stod(text_.substr(start, pos_ - start)));
        }
    };
}

const JsonValue& JsonValue::Get(const std::string& key) const
{
    static const JsonValue kNull;
    if (type_ != Type::Object)
        return kNull;

    for (const auto& [k, v] : object_)
    {
        if (k == key)
            return v;
    }
    return kNull;
}

JsonValue JsonValue::Parse(const std::string& text)
{
    Parser parser(text);
    return parser.Parse();
}
