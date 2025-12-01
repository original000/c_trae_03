#include "Parser.h"
#include "Combinators.h"
#include <iostream>
#include <chrono>
#include <cstring>
#include <experimental/string_view>

using std::experimental::string_view;

using namespace Parser;

// Parse Redis RESP bulk string
// Format: $<length>\r\n<data>\r\n
Parser<std::string_view> resp_bulk_string() {
    auto dollar = tag("$");
    auto crlf = tag("\r\n");
    auto digit_parser = many1(digit());
    auto length_parser = map(digit_parser, [](const std::vector<char>& digits) {
        int length = 0;
        for (char c : digits) {
            length = length * 10 + (c - '0');
        }
        return length;
    });
    auto data_parser = flat_map(length_parser, [](int length) {
        return take(static_cast<Position>(length));
    });
    return preceded(dollar, terminated(data_parser, crlf));
}

// Parse HTTP/1.1 simple request header
// Format: <method> <path> HTTP/1.1\r\n
struct HttpRequest {
    std::string_view method;
    std::string_view path;
};

Parser<HttpRequest> http_request() {
    auto space = tag(" ");
    auto http_version = tag("HTTP/1.1\r\n");
    auto method_parser = many1(alpha());
    auto path_parser = take_until(" ");
    auto method_str_parser = map(method_parser, [](const std::vector<char>& chars) {
        return std::string_view(chars.data(), chars.size());
    });
    auto combined = seq(method_str_parser, seq(path_parser, http_version));
    return map(combined, [](const SeqResult<std::string_view, SeqResult<std::string_view, std::string_view>>& res) {
        return HttpRequest{res.first, res.second.first};
    });
}

// Parse custom binary protocol
// Format: <magic: 0xCAFE> <length: uint16_le> <data: length bytes>

struct CustomProtocol {
    uint16_t length;
    std::string_view data;
};

Parser<CustomProtocol> custom_protocol() {
    auto magic = tag(std::string_view(reinterpret_cast<const char*>(&(const uint16_t{0xCAFE})), 2));
    auto length_parser = le_u16();
    auto data_parser = flat_map(length_parser, [](uint16_t length) {
        return take(static_cast<Position>(length));
    });
    auto combined = seq(length_parser, data_parser);
    return preceded(magic, map(combined, [](const SeqResult<uint16_t, std::string_view>& res) {
        return CustomProtocol{res.first, res.second};
    }));
}

// Benchmark: take(4) + tag("PING") 10000 times
void benchmark() {
    auto parser = seq(take(4), tag("PING"));
    const char* test_data = "0000PING0001PING0002PING...";
    // Create a large enough test data
    char* data = new char[10000 * 9]; // 4 + 4 + 1 separator? Wait, no, just concatenate
    for (int i = 0; i < 10000; ++i) {
        char prefix[5];
        snprintf(prefix, 5, "%04d", i);
        memcpy(data + i * 9, prefix, 4);
        memcpy(data + i * 9 + 4, "PING", 4);
        data[i * 9 + 8] = ' '; // separator
    }
    Input input(data, 10000 * 9);

    auto start = std::chrono::high_resolution_clock::now();

    int count = 0;
    while (true) {
        auto res = parser(input);
        if (!res) {
            break;
        }
        count++;
        input = res.remaining;
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();

    std::cout << "Benchmark: Parsed " << count << " times in " << duration << " microseconds" << std::endl;
    std::cout << "Average: " << (duration / (double)count) << " microseconds per parse" << std::endl;

    delete[] data;
}

int main() {
    // Test Redis RESP bulk string
    std::cout << "Testing Redis RESP bulk string..." << std::endl;
    const char* resp_data = "$5\r\nhello\r\n";
    auto resp_res = resp_bulk_string()(resp_data);
    if (resp_res) {
        std::cout << "Success: " << std::string(resp_res.value->data(), resp_res.value->size()) << std::endl;
    } else {
        std::cout << "Failed" << std::endl;
    }

    // Test HTTP/1.1 request
    std::cout << "\nTesting HTTP/1.1 request..." << std::endl;
    const char* http_data = "GET /index.html HTTP/1.1\r\n";
    auto http_res = http_request()(http_data);
    if (http_res) {
        std::cout << "Success: Method=" << std::string(http_res.value->method.data(), http_res.value->method.size()) 
                  << ", Path=" << std::string(http_res.value->path.data(), http_res.value->path.size()) << std::endl;
    } else {
        std::cout << "Failed" << std::endl;
    }

    // Test custom binary protocol
    std::cout << "\nTesting custom binary protocol..." << std::endl;
    char binary_data[] = {0xCA, 0xFE, 0x05, 0x00, 'h', 'e', 'l', 'l', 'o'};
    auto binary_res = custom_protocol()(std::string_view(binary_data, sizeof(binary_data)));
    if (binary_res) {
        std::cout << "Success: Length=" << binary_res.value->length 
                  << ", Data=" << std::string(binary_res.value->data.data(), binary_res.value->data.size()) << std::endl;
    } else {
        std::cout << "Failed" << std::endl;
    }

    // Run benchmark
    std::cout << "\nRunning benchmark..." << std::endl;
    benchmark();

    return 0;
}
