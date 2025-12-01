#include "FinalParser.h"
#include <iostream>
#include <string>
#include <vector>
#include <cstdint>
#include <chrono>

using namespace FinalParser;

// Redis RESP bulk string
struct BulkString {
    std::string data;
};

ValueResult<BulkString> redis_bulk_string(Input input) {
    // Check for $ prefix
    auto dollar_res = tag(input, "$");
    if (!dollar_res.success) {
        return ValueResult<BulkString>(input, false, BulkString());
    }

    // Parse length digits
    auto digits_res = many1_chars(digit, dollar_res.remaining);
    if (!digits_res.success) {
        return ValueResult<BulkString>(input, false, BulkString());
    }

    // Convert digits to integer
    std::string length_str(digits_res.value.begin(), digits_res.value.end());
    size_t length = std::stoul(length_str);

    // Check for CRLF
    auto crlf_res = tag(digits_res.remaining, "\r\n");
    if (!crlf_res.success) {
        return ValueResult<BulkString>(input, false, BulkString());
    }

    // Parse data
    auto data_res = take(crlf_res.remaining, length);
    if (!data_res.success) {
        return ValueResult<BulkString>(input, false, BulkString());
    }

    // Check for trailing CRLF
    auto trailing_crlf_res = tag(data_res.remaining, "\r\n");
    if (!trailing_crlf_res.success) {
        return ValueResult<BulkString>(input, false, BulkString());
    }

    return ValueResult<BulkString>(trailing_crlf_res.remaining, true, BulkString{data_res.value});
}

// HTTP/1.1 request
struct HttpRequest {
    std::string method;
    std::string path;
    std::string version;
};

ValueResult<HttpRequest> http_request(Input input) {
    // Parse method
    auto method_res = many1_chars(alpha, input);
    if (!method_res.success) {
        return ValueResult<HttpRequest>(input, false, HttpRequest());
    }
    std::string method(method_res.value.begin(), method_res.value.end());

    // Parse space
    auto space1_res = tag(method_res.remaining, " ");
    if (!space1_res.success) {
        return ValueResult<HttpRequest>(input, false, HttpRequest());
    }

    // Parse path
    auto path_res = take_until(space1_res.remaining, " ");
    if (!path_res.success) {
        return ValueResult<HttpRequest>(input, false, HttpRequest());
    }

    // Parse HTTP version
    auto version_res = tag(path_res.remaining, "HTTP/1.1");
    if (!version_res.success) {
        return ValueResult<HttpRequest>(input, false, HttpRequest());
    }

    return ValueResult<HttpRequest>(version_res.remaining, true, HttpRequest{method, path_res.value, version_res.value});
}

// Custom binary protocol
struct CustomProtocol {
    uint16_t magic;
    uint16_t length;
    std::string data;
};

ValueResult<CustomProtocol> custom_protocol(Input input) {
    // Parse magic number (0xCAFE)
    auto magic_res = le_u16(input);
    if (!magic_res.success || magic_res.value != 0xCAFE) {
        return ValueResult<CustomProtocol>(input, false, CustomProtocol());
    }

    // Parse length
    auto length_res = le_u16(magic_res.remaining);
    if (!length_res.success) {
        return ValueResult<CustomProtocol>(input, false, CustomProtocol());
    }

    // Parse data
    auto data_res = take(length_res.remaining, length_res.value);
    if (!data_res.success) {
        return ValueResult<CustomProtocol>(input, false, CustomProtocol());
    }

    return ValueResult<CustomProtocol>(data_res.remaining, true, CustomProtocol{magic_res.value, length_res.value, data_res.value});
}

int main() {
    // Test Redis RESP bulk string
    std::string redis_data = "$5\r\nhello\r\n";
    auto redis_res = redis_bulk_string(redis_data.c_str());
    if (redis_res.success) {
        std::cout << "Redis RESP Bulk String: " << redis_res.value.data << std::endl;
    } else {
        std::cout << "Failed to parse Redis RESP bulk string" << std::endl;
    }

    // Test HTTP/1.1 request
    std::string http_data = "GET /index.html HTTP/1.1";
    auto http_res = http_request(http_data.c_str());
    if (http_res.success) {
        std::cout << "HTTP Request: " << http_res.value.method << " " << http_res.value.path << " " << http_res.value.version << std::endl;
    } else {
        std::cout << "Failed to parse HTTP request" << std::endl;
    }

    // Test custom binary protocol
    unsigned char binary_data_unsigned[] = {0xFE, 0xCA, 0x05, 0x00, 'h', 'e', 'l', 'l', 'o', '\0'};
    char* binary_data = reinterpret_cast<char*>(binary_data_unsigned);
    auto binary_res = custom_protocol(binary_data);
    if (binary_res.success) {
        std::cout << "Custom Binary Protocol: magic=0x" << std::hex << binary_res.value.magic << ", length=" << std::dec << binary_res.value.length << ", data=" << binary_res.value.data << std::endl;
    } else {
        std::cout << "Failed to parse custom binary protocol" << std::endl;
    }

    // Benchmark take(4) + tag("PING")
    std::string ping_data = "PINGPINGPINGPINGPINGPINGPINGPINGPINGPING";
    const int iterations = 10000;

    auto start = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < iterations; i++) {
        Input current = ping_data.c_str();
        while (true) {
            auto take_res = take(current, 4);
            if (!take_res.success) break;
            auto tag_res = tag(take_res.remaining, "PING");
            if (!tag_res.success) break;
            current = tag_res.remaining;
        }
    }
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();

    std::cout << "Benchmark: " << iterations << " iterations took " << duration << " microseconds" << std::endl;

    return 0;
}
