#ifndef PARSER_H
#define PARSER_H

#include <experimental/string_view>
#include <utility>
#include <cctype>
#include <cstdint>
#include <algorithm>

// Custom optional type for C++14 compatibility
template <typename T>
class Optional {
private:
    bool has_value_;
    alignas(T) char storage_[sizeof(T)];

public:
    Optional() : has_value_(false) {}
    Optional(NullOptType) : has_value_(false) {}
    Optional(T&& value) : has_value_(true) {
        new (storage_) T(std::move(value));
    }
    Optional(const T& value) : has_value_(true) {
        new (storage_) T(value);
    }
    Optional(const Optional& other) : has_value_(other.has_value_) {
        if (has_value_) {
            new (storage_) T(*other);
        }
    }
    Optional(Optional&& other) noexcept : has_value_(other.has_value_) {
        if (has_value_) {
            new (storage_) T(std::move(*other));
            other.has_value_ = false;
        }
    }
    ~Optional() {
        if (has_value_) {
            reinterpret_cast<T*>(storage_)->~T();
        }
    }

    Optional& operator=(const Optional& other) {
        if (this == &other) return *this;
        if (has_value_) {
            reinterpret_cast<T*>(storage_)->~T();
        }
        if (other.has_value_) {
            new (storage_) T(*other);
            has_value_ = true;
        } else {
            has_value_ = false;
        }
        return *this;
    }

    Optional& operator=(Optional&& other) noexcept {
        if (this == &other) return *this;
        if (has_value_) {
            reinterpret_cast<T*>(storage_)->~T();
        }
        if (other.has_value_) {
            new (storage_) T(std::move(*other));
            has_value_ = true;
            other.has_value_ = false;
        } else {
            has_value_ = false;
        }
        return *this;
    }

    explicit operator bool() const { return has_value_; }

    T& operator*() { return *reinterpret_cast<T*>(storage_); }
    const T& operator*() const { return *reinterpret_cast<const T*>(storage_); }

    T* operator->() { return reinterpret_cast<T*>(storage_); }
    const T* operator->() const { return reinterpret_cast<const T*>(storage_); }

    bool has_value() const { return has_value_; }
};

constexpr struct NullOptType {} nullopt;


namespace Parser {

using std::experimental::string_view;
using Input = string_view;
using Position = Input::size_type;
using NullOptType = ::NullOptType;
constexpr NullOptType nullopt = ::nullopt;

template <typename T>
struct Result {
    Optional<T> value;
    Input remaining;
    Position consumed;

    Result() : value(nullopt), remaining(""), consumed(0) {}
    Result(T&& v, Input rem, Position cons) : value(std::move(v)), remaining(rem), consumed(cons) {}
    Result(NullOptType, Input rem, Position cons) : value(nullopt), remaining(rem), consumed(cons) {}
    Result(const Result& other) = default;
    Result(Result&& other) noexcept : value(std::move(other.value)), remaining(other.remaining), consumed(other.consumed) {}

    Result& operator=(const Result& other) = default;
    Result& operator=(Result&& other) noexcept {
        if (this == &other) return *this;
        value = std::move(other.value);
        remaining = other.remaining;
        consumed = other.consumed;
        return *this;
    }

    explicit operator bool() const { return value.has_value(); }
};

template <typename T>
using ParserFunc = Result<T>(*)(Input);

template <typename T>
class Parser {
public:
    using ValueType = T;

    explicit Parser(ParserFunc<T> func) : func_(func) {}

    Result<T> operator()(Input input) const {
        return func_(input);
    }

private:
    ParserFunc<T> func_;
};

// Basic parsers

Result<string_view> take_impl(Input input, Position n) {
    if (input.size() >= n) {
        return Result<string_view>(input.substr(0, n), input.substr(n), n);
    }
    return Result<string_view>(nullopt, input, 0);
}

Parser<string_view> take(Position n) {
    return Parser<string_view>([n](Input input) {
        return take_impl(input, n);
    });
}

Result<string_view> take_until_impl(Input input, string_view delim) {
    auto pos = input.find(delim);
    if (pos != Input::npos) {
        return Result<string_view>(input.substr(0, pos), input.substr(pos + delim.size()), pos + delim.size());
    }
    return Result<string_view>(nullopt, input, 0);
}

Parser<string_view> take_until(string_view delim) {
    return Parser<string_view>([delim](Input input) {
        return take_until_impl(input, delim);
    });
}

Result<string_view> tag_impl(Input input, string_view expected) {
    if (input.size() >= expected.size() && input.substr(0, expected.size()) == expected) {
        return Result<string_view>(expected, input.substr(expected.size()), expected.size());
    }
    return Result<string_view>(nullopt, input, 0);
}

Parser<string_view> tag(string_view expected) {
    return Parser<string_view>([expected](Input input) {
        return tag_impl(input, expected);
    });
}

Result<char> digit_impl(Input input) {
    if (!input.empty() && std::isdigit(static_cast<unsigned char>(input[0]))) {
        return Result<char>(input[0], input.substr(1), 1);
    }
    return Result<char>(nullopt, input, 0);
}

Parser<char> digit() {
    return Parser<char>(digit_impl);
}

Result<char> alpha_impl(Input input) {
    if (!input.empty() && std::isalpha(static_cast<unsigned char>(input[0]))) {
        return Result<char>(input[0], input.substr(1), 1);
    }
    return Result<char>(nullopt, input, 0);
}

Parser<char> alpha() {
    return Parser<char>(alpha_impl);
}

Result<uint32_t> hex_u32_impl(Input input) {
    if (input.size() < 8) {
        return Result<uint32_t>(nullopt, input, 0);
    }

    uint32_t value = 0;
    for (int i = 0; i < 8; ++i) {
        char c = input[i];
        uint32_t digit_val;
        if (std::isdigit(static_cast<unsigned char>(c))) {
            digit_val = c - '0';
        } else if (std::islower(static_cast<unsigned char>(c))) {
            digit_val = 10 + (c - 'a');
        } else if (std::isupper(static_cast<unsigned char>(c))) {
            digit_val = 10 + (c - 'A');
        } else {
            return Result<uint32_t>(nullopt, input, 0);
        }
        value = (value << 4) | digit_val;
    }

    return Result<uint32_t>(value, input.substr(8), 8);
}

Parser<uint32_t> hex_u32() {
    return Parser<uint32_t>(hex_u32_impl);
}

Result<uint16_t> le_u16_impl(Input input) {
    if (input.size() < 2) {
        return Result<uint16_t>(nullopt, input, 0);
    }

    uint16_t value = static_cast<uint8_t>(input[0]) | (static_cast<uint8_t>(input[1]) << 8);
    return Result<uint16_t>(value, input.substr(2), 2);
}

Parser<uint16_t> le_u16() {
    return Parser<uint16_t>(le_u16_impl);
}

} // namespace Parser

#define PARSER_LAMBDA(type, body) \
    Parser::Parser<type>([](Parser::Input input) { \
        return (body); \
    })

#endif // PARSER_H
