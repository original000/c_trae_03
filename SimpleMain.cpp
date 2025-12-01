#include "SimpleParser.h"
#include <iostream>
#include <chrono>
#include <cstring>

using namespace SimpleParser;

// Parse Redis RESP bulk string
// Format: $<length>\r\n<data>\r\n
ValueResult<std::string> resp_bulk_string(Input input) {
    auto dollar_res = tag(input, "$");
    if (!dollar_res.success) {
        return ValueResult<std::string>(input, false, "");
    }

    auto digits_res = many1(digit, dollar_res.remaining);
    if (!digits_res.success) {
        return ValueResult<std::string>(input, false, "");
    }

    int length = 0;
    for (char c : digits_res.value) {
        length = length * 10 + (c - '0');
    }

    auto crlf1_res = tag(digits_res.remaining, "\r\n");
    if (!crlf1_res.success) {
        return ValueResult<std::string>(input, false, "");
    }

    auto data_res = take(crlf1_res.remaining, static_cast<size_t>(length));
    if (!data_res.success) {
        return ValueResult<std::string>(input, false, "");
    }

    auto crlf2_res = tag(data_res.remaining, "\r\n");
    if (!crlf2_res.success) {
        return ValueResult<std::string>(input, false, "");
    }

    return ValueResult<std::string>(crlf2_res.remaining, true, data_res.value);
}

// Parse HTTP/1.1 simple request header
// Format: <method> <path> HTTP/1.1\r\n
struct HttpRequest {
    std::string method;
    std::string path;
};

ValueResult<HttpRequest> http_request(Input input) {
    auto method_res = many1(alpha, input);
    if (!method_res.success) {
        return ValueResult<HttpRequest>(input, false, HttpRequest());
    }

    std::string method(method_res.value.begin(), method_res.value.end());

    auto space1_res = tag(method_res.remaining, " ");
    if (!space1_res.success) {
        return ValueResult<HttpRequest>(input, false, HttpRequest());
    }

    auto path_res = take_until(space1_res.remaining, " ");
    if (!path_res.success) {
        return ValueResult<HttpRequest>(input, false, HttpRequest());
    }

    auto http_res = tag(path_res.remaining, "HTTP/1.1\r\n");
    if (!http_res.success) {
        return ValueResult<HttpRequest>(input, false, HttpRequest());
    }

    return ValueResult<HttpRequest>(http_res.remaining, true, HttpRequest{method, path_res.value});
}

// Parse custom binary protocol
// Format: <magic: 0xCAFE> <length: uint16_le> <data: length bytes>

struct CustomProtocol {
    uint16_t length;
    std::string data;
};

ValueResult<CustomProtocol> custom_protocol(Input input) {
    // Check magic number 0xCAFE (little-endian)
    if (input[0] != 0xCA || input[1] != 0xFE) {
        return ValueResult<CustomProtocol>(input, false, CustomProtocol());
    }

    auto length_res = le_u16(input + 2);
    if (!length_res.success) {
        return ValueResult<CustomProtocol>(input, false, CustomProtocol());
    }

    auto data_res = take(length_res.remaining, static_cast<size_t>(length_res.value));
    if (!data_res.success) {
        return ValueResult<CustomProtocol>(input, false, CustomProtocol());
    }

    return ValueResult<CustomProtocol>(data_res.remaining, true, CustomProtocol{length_res.value, data_res.value});
}

// Benchmark: take(4) + tag("PING") 10000 times
void benchmark() {
    const char* test_data = "0000PING0001PING0002PING0003PING0004PING0005PING0006PING0007PING0008PING0009PING";
    // Create a large enough test data
    char* data = new char[10000 * 9]; // 4 + 4 + 1 separator
    for (int i = 0; i < 10000; ++i) {
        char prefix[5];
        snprintf(prefix, 5, "%04d", i);
        memcpy(data + i * 9, prefix, 4);
        memcpy(data + i * 9 + 4, "PING", 4);
        data[i * 9 + 8] = ' ';
    }
    data[10000 * 9 - 1] = '\0'; // Null terminate

    Input input = data;
    auto start = std::chrono::high_resolution_clock::now();

    int count = 0;
    while (true) {
        auto take_res = take(input, 4);
        if (!take_res.success) {
            break;
        }
        auto ping_res = tag(take_res.remaining, "PING");
        if (!ping_res.success) {
            break;
        }
        count++;
        input = ping_res.remaining;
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
    auto resp_res = resp_bulk_string(resp_data);
    if (resp_res.success) {
        std::cout << "Success: " << resp_res.value << std::endl;
    } else {
        std::cout << "Failed" << std::endl;
    }

    // Test HTTP/1.1 request
    std::cout << "\nTesting HTTP/1.1 request..." << std::endl;
    const char* http_data = "GET /index.html HTTP/1.1\r\n";
    auto http_res = http_request(http_data);
    if (http_res.success) {
        std::cout << "Success: Method=" << http_res.value.method 
                  << ", Path=" << http_res.value.path << std::endl;
    } else {
        std::cout << "Failed" << std::endl;
    }

    // Test custom binary protocol
    std::cout << "\nTesting custom binary protocol..." << std::endl;
    char binary_data[] = {0xCA, 0xFE, 0x05, 0x00, 'h', 'e', 'l', 'l', 'o', '\0'};
    auto binary_res = custom_protocol(binary_data);
    if (binary_res.success) {
        std::cout << "Success: Length=" << binary_res.value.length 
                  << ", Data=" << binary_res.value.data << std::endl;
    } else {
        std::cout << "Failed" << std::endl;
    }

    // Run benchmark
    std::cout << "\nRunning benchmark..." << std::endl;
    benchmark();

    return 0;
}
