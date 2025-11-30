// 简化版 JSON 库，仅支持基本功能
// 用于 C++14 环境

#ifndef JSON_HPP
#define JSON_HPP

#include <string>
#include <vector>
#include <map>
#include <stdexcept>
#include <sstream>
#include <iostream>
#include <algorithm>
#include <cctype>

namespace nlohmann {

enum class value_t {
    null,
    boolean,
    number,
    string,
    array,
    object
};

class json {
public:
    // 构造函数
    json() : type_(value_t::null) {}
    json(std::nullptr_t) : type_(value_t::null) {}
    json(bool b) : type_(value_t::boolean), bool_val_(b) {}
    json(int i) : type_(value_t::number), num_val_(i) {}
    json(double d) : type_(value_t::number), num_val_(d) {}
    json(const std::string& s) : type_(value_t::string), str_val_(s) {}
    json(const char* s) : type_(value_t::string), str_val_(s) {}
    json(const std::vector<json>& v) : type_(value_t::array), arr_val_(v) {}
    json(const std::map<std::string, json>& m) : type_(value_t::object), obj_val_(m) {}

    // 类型检查
    value_t type() const { return type_; }
    bool is_null() const { return type_ == value_t::null; }
    bool is_boolean() const { return type_ == value_t::boolean; }
    bool is_number() const { return type_ == value_t::number; }
    bool is_string() const { return type_ == value_t::string; }
    bool is_array() const { return type_ == value_t::array; }
    bool is_object() const { return type_ == value_t::object; }

    // 值获取
    bool get_bool() const { if (is_boolean()) return bool_val_; throw std::runtime_error("Type error: not boolean"); }
    double get_number() const { if (is_number()) return num_val_; throw std::runtime_error("Type error: not number"); }
    const std::string& get_string() const { if (is_string()) return str_val_; throw std::runtime_error("Type error: not string"); }
    const std::vector<json>& get_array() const { if (is_array()) return arr_val_; throw std::runtime_error("Type error: not array"); }
    const std::map<std::string, json>& get_object() const { if (is_object()) return obj_val_; throw std::runtime_error("Type error: not object"); }

    // 非 const 值获取
    std::vector<json>& get_array() { if (is_array()) return arr_val_; throw std::runtime_error("Type error: not array"); }
    std::map<std::string, json>& get_object() { if (is_object()) return obj_val_; throw std::runtime_error("Type error: not object"); }

    // 数组和对象访问
    json& operator[](size_t idx) { if (is_array() && idx < arr_val_.size()) return arr_val_[idx]; throw std::runtime_error("Out of range"); }
    const json& operator[](size_t idx) const { if (is_array() && idx < arr_val_.size()) return arr_val_[idx]; throw std::runtime_error("Out of range"); }
    json& operator[](const std::string& key) { if (!is_object()) { type_ = value_t::object; obj_val_.clear(); } return obj_val_[key]; }
    const json& operator[](const std::string& key) const { if (is_object()) { auto it = obj_val_.find(key); if (it != obj_val_.end()) return it->second; } throw std::runtime_error("Key not found"); }

    // 大小
    size_t size() const {
        switch (type_) {
            case value_t::array: return arr_val_.size();
            case value_t::object: return obj_val_.size();
            default: return 0;
        }
    }

    // 解析 JSON 字符串
    static json parse(const std::string& s) {
        size_t pos = 0;
        return parse_value(s, pos);
    }

    // 序列化 JSON 到字符串
    std::string dump() const {
        std::ostringstream oss;
        serialize(oss);
        return oss.str();
    }

private:
    value_t type_;
    bool bool_val_;
    double num_val_;
    std::string str_val_;
    std::vector<json> arr_val_;
    std::map<std::string, json> obj_val_;

    // 解析辅助函数
    static void skip_whitespace(const std::string& s, size_t& pos) {
        while (pos < s.size() && std::isspace(static_cast<unsigned char>(s[pos]))) pos++;
    }

    static json parse_value(const std::string& s, size_t& pos) {
        skip_whitespace(s, pos);
        if (pos >= s.size()) throw std::runtime_error("Unexpected end of input");

        char c = s[pos];
        if (c == 'n') return parse_null(s, pos);
        if (c == 't' || c == 'f') return parse_boolean(s, pos);
        if (c == '-' || std::isdigit(static_cast<unsigned char>(c))) return parse_number(s, pos);
        if (c == '"') return parse_string(s, pos);
        if (c == '[') return parse_array(s, pos);
        if (c == '{') return parse_object(s, pos);

        throw std::runtime_error("Unexpected character");
    }

    static json parse_null(const std::string& s, size_t& pos) {
        if (pos + 3 >= s.size() || s.substr(pos, 4) != "null") throw std::runtime_error("Invalid null literal");
        pos += 4;
        return nullptr;
    }

    static json parse_boolean(const std::string& s, size_t& pos) {
        if (pos + 3 < s.size() && s.substr(pos, 4) == "true") { pos += 4; return true; }
        if (pos + 4 < s.size() && s.substr(pos, 5) == "false") { pos += 5; return false; }
        throw std::runtime_error("Invalid boolean literal");
    }

    static json parse_number(const std::string& s, size_t& pos) {
        size_t start = pos;
        if (s[pos] == '-') pos++;
        if (pos >= s.size() || !std::isdigit(static_cast<unsigned char>(s[pos]))) throw std::runtime_error("Invalid number");
        while (pos < s.size() && std::isdigit(static_cast<unsigned char>(s[pos]))) pos++;
        if (pos < s.size() && s[pos] == '.') {
            pos++;
            if (pos >= s.size() || !std::isdigit(static_cast<unsigned char>(s[pos]))) throw std::runtime_error("Invalid number");
            while (pos < s.size() && std::isdigit(static_cast<unsigned char>(s[pos]))) pos++;
        }
        if (pos < s.size() && (s[pos] == 'e' || s[pos] == 'E')) {
            pos++;
            if (pos < s.size() && (s[pos] == '+' || s[pos] == '-')) pos++;
            if (pos >= s.size() || !std::isdigit(static_cast<unsigned char>(s[pos]))) throw std::runtime_error("Invalid number");
            while (pos < s.size() && std::isdigit(static_cast<unsigned char>(s[pos]))) pos++;
        }
        return std::stod(s.substr(start, pos - start));
    }

    static json parse_string(const std::string& s, size_t& pos) {
        pos++;
        std::string result;
        while (pos < s.size()) {
            char c = s[pos];
            if (c == '"') { pos++; return result; }
            if (c == '\\') {
                pos++;
                if (pos >= s.size()) throw std::runtime_error("Invalid escape sequence");
                c = s[pos];
                switch (c) {
                    case '"': result += '"'; break;
                    case '\\': result += '\\'; break;
                    case '/': result += '/'; break;
                    case 'b': result += '\b'; break;
                    case 'f': result += '\f'; break;
                    case 'n': result += '\n'; break;
                    case 'r': result += '\r'; break;
                    case 't': result += '\t'; break;
                    default: throw std::runtime_error("Invalid escape sequence");
                }
            } else {
                result += c;
            }
            pos++;
        }
        throw std::runtime_error("Unexpected end of input");
    }

    static json parse_array(const std::string& s, size_t& pos) {
        pos++;
        std::vector<json> result;
        skip_whitespace(s, pos);
        if (pos < s.size() && s[pos] == ']') { pos++; return result; }
        while (pos < s.size()) {
            result.push_back(parse_value(s, pos));
            skip_whitespace(s, pos);
            if (pos >= s.size()) throw std::runtime_error("Unexpected end of input");
            if (s[pos] == ']') { pos++; return result; }
            if (s[pos] == ',') { pos++; } else { throw std::runtime_error("Unexpected character"); }
        }
        throw std::runtime_error("Unexpected end of input");
    }

    static json parse_object(const std::string& s, size_t& pos) {
        pos++;
        std::map<std::string, json> result;
        skip_whitespace(s, pos);
        if (pos < s.size() && s[pos] == '}') { pos++; return result; }
        while (pos < s.size()) {
            skip_whitespace(s, pos);
            if (pos >= s.size() || s[pos] != '"') throw std::runtime_error("Unexpected character");
            std::string key = parse_string(s, pos).get_string();
            skip_whitespace(s, pos);
            if (pos >= s.size() || s[pos] != ':') throw std::runtime_error("Unexpected character");
            pos++;
            json value = parse_value(s, pos);
            result[key] = value;
            skip_whitespace(s, pos);
            if (pos >= s.size()) throw std::runtime_error("Unexpected end of input");
            if (s[pos] == '}') { pos++; return result; }
            if (s[pos] == ',') { pos++; } else { throw std::runtime_error("Unexpected character"); }
        }
        throw std::runtime_error("Unexpected end of input");
    }

    // 序列化辅助函数
    void serialize(std::ostringstream& oss) const {
        switch (type_) {
            case value_t::null: oss << "null"; break;
            case value_t::boolean: oss << (bool_val_ ? "true" : "false"); break;
            case value_t::number: oss << num_val_; break;
            case value_t::string: serialize_string(oss, str_val_); break;
            case value_t::array: serialize_array(oss); break;
            case value_t::object: serialize_object(oss); break;
        }
    }

    static void serialize_string(std::ostringstream& oss, const std::string& s) {
        oss << '"';
        for (char c : s) {
            switch (c) {
                case '"': oss << '\\' << '"'; break;
                case '\\': oss << '\\' << '\\'; break;
                case '\b': oss << '\\' << 'b'; break;
                case '\f': oss << '\\' << 'f'; break;
                case '\n': oss << '\\' << 'n'; break;
                case '\r': oss << '\\' << 'r'; break;
                case '\t': oss << '\\' << 't'; break;
                default: oss << c; break;
            }
        }
        oss << '"';
    }

    void serialize_array(std::ostringstream& oss) const {
        oss << '[';
        for (size_t i = 0; i < arr_val_.size(); i++) {
            if (i > 0) oss << ',';
            arr_val_[i].serialize(oss);
        }
        oss << ']';
    }

    void serialize_object(std::ostringstream& oss) const {
        oss << '{';
        auto it = obj_val_.begin();
        while (it != obj_val_.end()) {
            if (it != obj_val_.begin()) oss << ',';
            serialize_string(oss, it->first);
            oss << ':';
            it->second.serialize(oss);
            ++it;
        }
        oss << '}';
    }
};

// 输出运算符
inline std::ostream& operator<<(std::ostream& os, const json& j) {
    os << j.dump();
    return os;
}

} // namespace nlohmann

#endif // JSON_HPP