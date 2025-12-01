#include "IntegerCodec.h"
#include <algorithm>
#include <cassert>

// ZigZag encoding implementation
uint32_t IntegerCodec::zigzagEncode(int32_t value) {
    return (static_cast<uint32_t>(value) << 1) ^ (value >> 31);
}

int32_t IntegerCodec::zigzagDecode(uint32_t value) {
    return static_cast<int32_t>((value >> 1) ^ -(value & 1));
}

// Delta encoding implementation
void IntegerCodec::deltaEncode(const std::vector<int32_t>& input, std::vector<int32_t>& output) {
    if (input.empty()) return;
    
    output.resize(input.size());
    output[0] = input[0];
    
    for (size_t i = 1; i < input.size(); ++i) {
        output[i] = input[i] - input[i-1];
    }
}

void IntegerCodec::deltaDecode(const std::vector<int32_t>& input, std::vector<int32_t>& output) {
    if (input.empty()) return;
    
    output.resize(input.size());
    output[0] = input[0];
    
    for (size_t i = 1; i < input.size(); ++i) {
        output[i] = output[i-1] + input[i];
    }
}

// Google Varint (LEB128) encoding implementation
void IntegerCodec::varintEncode(const std::vector<uint32_t>& input, std::vector<uint8_t>& output) {
    output.clear();
    
    for (uint32_t value : input) {
        while (value >= 0x80) {
            output.push_back(static_cast<uint8_t>((value & 0x7F) | 0x80));
            value >>= 7;
        }
        output.push_back(static_cast<uint8_t>(value));
    }
}

// Google Varint (LEB128) decoding implementation
void IntegerCodec::varintDecode(const std::vector<uint8_t>& input, std::vector<uint32_t>& output) {
    output.clear();
    
    size_t i = 0;
    while (i < input.size()) {
        uint32_t value = 0;
        int shift = 0;
        
        while (i < input.size()) {
            uint8_t byte = input[i++];
            value |= static_cast<uint32_t>((byte & 0x7F) << shift);
            
            if (!(byte & 0x80)) break;
            
            shift += 7;
            if (shift >= 32) {
                // Invalid varint (too long)
                output.clear();
                return;
            }
        }
        
        output.push_back(value);
    }
}

// Group Varint encoding implementation (4 integers per group)
void IntegerCodec::groupVarintEncode(const std::vector<uint32_t>& input, std::vector<uint8_t>& output) {
    output.clear();
    if (input.empty()) return;
    
    size_t numGroups = (input.size() + 3) / 4;
    size_t outputSize = numGroups * (1 + 4 * 4); // 1 byte header + 4*4 bytes max per group
    output.reserve(outputSize);
    
    for (size_t group = 0; group < numGroups; ++group) {
        uint8_t header = 0;
        uint8_t sizes[4] = {0, 0, 0, 0};
        uint32_t values[4] = {0, 0, 0, 0};
        
        // Get the 4 values for this group
        for (int i = 0; i < 4; ++i) {
            size_t index = group * 4 + i;
            if (index < input.size()) {
                values[i] = input[index];
                
                // Determine the size needed for this value
                if (values[i] < (1 << 8)) sizes[i] = 1;
                else if (values[i] < (1 << 16)) sizes[i] = 2;
                else if (values[i] < (1 << 24)) sizes[i] = 3;
                else sizes[i] = 4;
                
                header |= (sizes[i] - 1) << (i * 2);
            }
        }
        
        // Write header
        output.push_back(header);
        
        // Write each value according to its size
        for (int i = 0; i < 4; ++i) {
            if (sizes[i] == 0) continue;
            
            for (int j = 0; j < sizes[i]; ++j) {
                output.push_back(static_cast<uint8_t>((values[i] >> (j * 8)) & 0xFF));
            }
        }
    }
}

// Group Varint decoding implementation
void IntegerCodec::groupVarintDecode(const std::vector<uint8_t>& input, std::vector<uint32_t>& output) {
    output.clear();
    if (input.empty()) return;
    
    size_t i = 0;
    while (i < input.size()) {
        if (i >= input.size()) break;
        
        uint8_t header = input[i++];
        uint8_t sizes[4];
        
        // Extract sizes from header
        for (int j = 0; j < 4; ++j) {
            sizes[j] = ((header >> (j * 2)) & 0x3) + 1;
        }
        
        // Decode each value
        for (int j = 0; j < 4; ++j) {
            if (i + sizes[j] > input.size()) {
                // Invalid input
                output.clear();
                return;
            }
            
            uint32_t value = 0;
            for (int k = 0; k < sizes[j]; ++k) {
                value |= static_cast<uint32_t>(input[i + k]) << (k * 8);
            }
            
            output.push_back(value);
            i += sizes[j];
        }
    }
}

// Calculate compression ratio
double IntegerCodec::calculateCompressionRatio(size_t originalSize, size_t compressedSize) {
    if (originalSize == 0) return 0.0;
    return static_cast<double>(originalSize) / static_cast<double>(compressedSize);
}
