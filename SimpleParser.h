#ifndef SIMPLE_PARSER_H
#define SIMPLE_PARSER_H

#include <string>
#include <vector>
#include <cstdint>
#include <cctype>
#include <utility>
#include <stdexcept>

namespace SimpleParser {

using Input = const char*;

struct ParseResult {
    const char* remaining;
    bool success;

    ParseResult(const char* rem, bool succ) : remaining(rem), success(succ) {}
};

template <typename T>
struct ValueResult : public ParseResult {
    T value;

    ValueResult(const char* rem, bool succ, const T& val) : ParseResult(rem, succ), value(val) {}
    ValueResult(const char* rem, bool succ, T&& val) : ParseResult(rem, succ), value(std::move(val)) {}
};

// Basic parsers

ValueResult<std::string> take(Input input, size_t n) {
    if (n == 0) {
        return ValueResult<std::string>(input, true, "");
    }
    const char* p = input;
    while (n > 0 && *p != '\0') {
        p++;
        n--;
    }
    if (n == 0) {
        return ValueResult<std::string>(p, true, std::string(input, p - input));
    }
    return ValueResult<std::string>(input, false, "");
}

ValueResult<std::string> take_until(Input input, const std::string& delim) {
    const char* p = input;
    while (*p != '\0') {
        bool match = true;
        for (size_t i = 0; i < delim.size(); i++) {
            if (p[i] != delim[i]) {
                match = false;
                break;
            }
        }
        if (match) {
            return ValueResult<std::string>(p + delim.size(), true, std::string(input, p - input));
        }
        p++;
    }
    return ValueResult<std::string>(input, false, "");
}

ValueResult<std::string> tag(Input input, const std::string& expected) {
    const char* p = input;
    for (size_t i = 0; i < expected.size(); i++) {
        if (p[i] != expected[i]) {
            return ValueResult<std::string>(input, false, "");
        }
    }
    return ValueResult<std::string>(p + expected.size(), true, expected);
}

ValueResult<char> digit(Input input) {
    if (std::isdigit(static_cast<unsigned char>(*input))) {
        return ValueResult<char>(input + 1, true, *input);
    }
    return ValueResult<char>(input, false, '\0');
}

ValueResult<char> alpha(Input input) {
    if (std::isalpha(static_cast<unsigned char>(*input))) {
        return ValueResult<char>(input + 1, true, *input);
    }
    return ValueResult<char>(input, false, '\0');
}

ValueResult<uint32_t> hex_u32(Input input) {
    const char* p = input;
    uint32_t value = 0;
    for (int i = 0; i < 8; i++) {
        if (*p == '\0') {
            return ValueResult<uint32_t>(input, false, 0);
        }
        char c = *p;
        uint32_t digit_val;
        if (std::isdigit(static_cast<unsigned char>(c))) {
            digit_val = c - '0';
        } else if (std::islower(static_cast<unsigned char>(c))) {
            digit_val = 10 + (c - 'a');
        } else if (std::isupper(static_cast<unsigned char>(c))) {
            digit_val = 10 + (c - 'A');
        } else {
            return ValueResult<uint32_t>(input, false, 0);
        }
        value = (value << 4) | digit_val;
        p++;
    }
    return ValueResult<uint32_t>(p, true, value);
}

ValueResult<uint16_t> le_u16(Input input) {
    if (input[0] == '\0' || input[1] == '\0') {
        return ValueResult<uint16_t>(input, false, 0);
    }
    uint16_t value = static_cast<uint8_t>(input[0]) | (static_cast<uint8_t>(input[1]) << 8);
    return ValueResult<uint16_t>(input + 2, true, value);
}

// Combinators

template <typename T1, typename T2>
struct Pair {
    T1 first;
    T2 second;

    Pair(T1&& f, T2&& s) : first(std::move(f)), second(std::move(s)) {}
    Pair(const T1& f, const T2& s) : first(f), second(s) {}
};

template <typename T1, typename T2>
ValueResult<Pair<T1, T2>> seq(const ValueResult<T1>& res1, const ValueResult<T2>& (*res2_func)(Input)) {
    if (!res1.success) {
        return ValueResult<Pair<T1, T2>>(res1.remaining, false, Pair<T1, T2>(T1(), T2()));
    }
    auto res2 = res2_func(res1.remaining);
    if (!res2.success) {
        return ValueResult<Pair<T1, T2>>(res1.remaining, false, Pair<T1, T2>(T1(), T2()));
    }
    return ValueResult<Pair<T1, T2>>(res2.remaining, true, Pair<T1, T2>(std::move(res1.value), std::move(res2.value)));
}

template <typename T>
ValueResult<std::vector<T>> many0(const ValueResult<T>& (*parser)(Input), Input input) {
    std::vector<T> results;
    const char* current = input;

    while (true) {
        auto res = parser(current);
        if (!res.success) {
            break;
        }
        results.push_back(std::move(res.value));
        current = res.remaining;
    }

    return ValueResult<std::vector<T>>(current, true, std::move(results));
}

template <typename T>
ValueResult<std::vector<T>> many1(const ValueResult<T>& (*parser)(Input), Input input) {
    auto first_res = parser(input);
    if (!first_res.success) {
        return ValueResult<std::vector<T>>(input, false, std::vector<T>());
    }

    std::vector<T> results;
    results.push_back(std::move(first_res.value));
    const char* current = first_res.remaining;

    while (true) {
        auto res = parser(current);
        if (!res.success) {
            break;
        }
        results.push_back(std::move(res.value));
        current = res.remaining;
    }

    return ValueResult<std::vector<T>>(current, true, std::move(results));
}

} // namespace SimpleParser

#endif // SIMPLE_PARSER_H
