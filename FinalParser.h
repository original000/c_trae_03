#ifndef FINAL_PARSER_H
#define FINAL_PARSER_H

#include <string>
#include <vector>
#include <cstdint>
#include <cctype>
#include <utility>
#include <stdexcept>

namespace FinalParser {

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
    const unsigned char* uinput = reinterpret_cast<const unsigned char*>(input);
    // 不检查字节是否为'\0'，直接解析两个字节
    uint16_t value = uinput[0] | (uinput[1] << 8);
    return ValueResult<uint16_t>(input + 2, true, value);
}

// Helper functions for many0 and many1

template <typename T>
ValueResult<std::vector<T>> many0_impl(ValueResult<T> (*parser)(Input), Input input) {
    std::vector<T> results;
    const char* current = input;

    while (true) {
        ValueResult<T> res = parser(current);
        if (!res.success) {
            break;
        }
        results.push_back(res.value);
        current = res.remaining;
    }

    return ValueResult<std::vector<T>>(current, true, results);
}

template <typename T>
ValueResult<std::vector<T>> many1_impl(ValueResult<T> (*parser)(Input), Input input) {
    ValueResult<T> first_res = parser(input);
    if (!first_res.success) {
        return ValueResult<std::vector<T>>(input, false, std::vector<T>());
    }

    std::vector<T> results;
    results.push_back(first_res.value);
    const char* current = first_res.remaining;

    while (true) {
        ValueResult<T> res = parser(current);
        if (!res.success) {
            break;
        }
        results.push_back(res.value);
        current = res.remaining;
    }

    return ValueResult<std::vector<T>>(current, true, results);
}

// Explicit instantiations for char
ValueResult<std::vector<char>> many0_chars(ValueResult<char> (*parser)(Input), Input input) {
    return many0_impl(parser, input);
}

ValueResult<std::vector<char>> many1_chars(ValueResult<char> (*parser)(Input), Input input) {
    return many1_impl(parser, input);
}

} // namespace FinalParser

#endif // FINAL_PARSER_H
