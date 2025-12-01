#ifndef JSON_PARSER_H
#define JSON_PARSER_H

#include <string>
#include <vector>
#include <map>
#include <stdexcept>

class JsonValue {
public:
    enum Type {
        NULL_TYPE,
        BOOLEAN,
        NUMBER,
        STRING,
        ARRAY,
        OBJECT
    };

    JsonValue() : type(NULL_TYPE) {}
    JsonValue(bool b) : type(BOOLEAN), boolean_value(b) {}
    JsonValue(double n) : type(NUMBER), number_value(n) {}
    JsonValue(const std::string& s) : type(STRING), string_value(s) {}
    JsonValue(const char* s) : type(STRING), string_value(s) {}
    JsonValue(const std::vector<JsonValue>& a) : type(ARRAY), array_value(a) {}
    JsonValue(const std::map<std::string, JsonValue>& o) : type(OBJECT), object_value(o) {}

    Type getType() const { return type; }

    bool asBoolean() const {
        if (type != BOOLEAN) throw std::runtime_error("Not a boolean");
        return boolean_value;
    }

    double asNumber() const {
        if (type != NUMBER) throw std::runtime_error("Not a number");
        return number_value;
    }

    std::string asString() const {
        if (type != STRING) throw std::runtime_error("Not a string");
        return string_value;
    }

    std::vector<JsonValue> asArray() const {
        if (type != ARRAY) throw std::runtime_error("Not an array");
        return array_value;
    }

    std::map<std::string, JsonValue> asObject() const {
        if (type != OBJECT) throw std::runtime_error("Not an object");
        return object_value;
    }

    bool hasKey(const std::string& key) const {
        if (type != OBJECT) return false;
        return object_value.find(key) != object_value.end();
    }

    const JsonValue& operator[](const std::string& key) const {
        if (type != OBJECT) throw std::runtime_error("Not an object");
        auto it = object_value.find(key);
        if (it == object_value.end()) throw std::runtime_error("Key not found: " + key);
        return it->second;
    }

    const JsonValue& operator[](size_t index) const {
        if (type != ARRAY) throw std::runtime_error("Not an array");
        if (index >= array_value.size()) throw std::runtime_error("Index out of bounds");
        return array_value[index];
    }

    size_t size() const {
        if (type == ARRAY) return array_value.size();
        if (type == OBJECT) return object_value.size();
        throw std::runtime_error("Size not applicable");
    }

private:
    Type type;
    bool boolean_value;
    double number_value;
    std::string string_value;
    std::vector<JsonValue> array_value;
    std::map<std::string, JsonValue> object_value;
};

class JsonParser {
public:
    static JsonValue parse(const std::string& json) {
        size_t index = 0;
        std::string str = json;
        skipWhitespace(index, str);
        return parseValue(index, str);
    }

private:

    static void skipWhitespace(size_t& index, const std::string& str) {
        while (index < str.size() && std::isspace(str[index])) {
            index++;
        }
    }

    static JsonValue parseValue(size_t& index, const std::string& str) {
        skipWhitespace(index, str);
        if (index >= str.size()) throw std::runtime_error("Unexpected end of JSON");

        char c = str[index];
        if (c == 'n') return parseNull(index, str);
        if (c == 't' || c == 'f') return parseBoolean(index, str);
        if (c == '"') return parseString(index, str);
        if (c == '[' || c == '{') return parseContainer(index, str);
        if (std::isdigit(c) || c == '-') return parseNumber(index, str);

        throw std::runtime_error("Unexpected character: " + std::string(1, c));
    }

    static JsonValue parseNull(size_t& index, const std::string& str) {
        if (str.substr(index, 4) != "null") throw std::runtime_error("Invalid null");
        index += 4;
        return JsonValue();
    }

    static JsonValue parseBoolean(size_t& index, const std::string& str) {
        if (str.substr(index, 4) == "true") {
            index += 4;
            return JsonValue(true);
        } else if (str.substr(index, 5) == "false") {
            index += 5;
            return JsonValue(false);
        } else {
            throw std::runtime_error("Invalid boolean");
        }
    }

    static JsonValue parseString(size_t& index, const std::string& str) {
        index++;
        std::string s;
        while (index < str.size()) {
            char c = str[index];
            if (c == '"') {
                index++;
                return JsonValue(s);
            } else if (c == '\\') {
                index++;
                if (index >= str.size()) throw std::runtime_error("Unexpected end of string");
                c = str[index];
                switch (c) {
                    case '"': s += '"'; break;
                    case '\\': s += '\\'; break;
                    case '/': s += '/'; break;
                    case 'b': s += '\b'; break;
                    case 'f': s += '\f'; break;
                    case 'n': s += '\n'; break;
                    case 'r': s += '\r'; break;
                    case 't': s += '\t'; break;
                    default: throw std::runtime_error("Invalid escape sequence");
                }
            } else {
                s += c;
            }
            index++;
        }
        throw std::runtime_error("Unterminated string");
    }

    static JsonValue parseContainer(size_t& index, const std::string& str) {
        char c = str[index];
        index++;
        if (c == '[') {
            std::vector<JsonValue> arr;
            skipWhitespace(index, str);
            while (index < str.size() && str[index] != ']') {
                arr.push_back(parseValue(index, str));
                skipWhitespace(index, str);
                if (index < str.size() && str[index] == ',') {
                    index++;
                    skipWhitespace(index, str);
                }
            }
            if (index >= str.size() || str[index] != ']') throw std::runtime_error("Unterminated array");
            index++;
            return JsonValue(arr);
        } else if (c == '{') {
            std::map<std::string, JsonValue> obj;
            skipWhitespace(index, str);
            while (index < str.size() && str[index] != '}') {
                JsonValue key = parseString(index, str);
                skipWhitespace(index, str);
                if (index >= str.size() || str[index] != ':') throw std::runtime_error("Expected colon");
                index++;
                JsonValue value = parseValue(index, str);
                obj[key.asString()] = value;
                skipWhitespace(index, str);
                if (index < str.size() && str[index] == ',') {
                    index++;
                    skipWhitespace(index, str);
                }
            }
            if (index >= str.size() || str[index] != '}') throw std::runtime_error("Unterminated object");
            index++;
            return JsonValue(obj);
        } else {
            throw std::runtime_error("Unexpected container character");
        }
    }

    static JsonValue parseNumber(size_t& index, const std::string& str) {
        size_t start = index;
        if (str[index] == '-') index++;
        while (index < str.size() && std::isdigit(str[index])) index++;
        if (index < str.size() && str[index] == '.') {
            index++;
            while (index < str.size() && std::isdigit(str[index])) index++;
        }
        if (index < str.size() && (str[index] == 'e' || str[index] == 'E')) {
            index++;
            if (index < str.size() && (str[index] == '+' || str[index] == '-')) index++;
            while (index < str.size() && std::isdigit(str[index])) index++;
        }
        std::string numStr = str.substr(start, index - start);
        return JsonValue(std::stod(numStr));
    }
};

#endif // JSON_PARSER_H
