#ifndef INTEGER_CODEC_H
#define INTEGER_CODEC_H

#include <vector>
#include <cstdint>
#include <string>

class IntegerCodec {
public:
    // ZigZag encoding: converts signed integers to unsigned for better compression
    static uint32_t zigzagEncode(int32_t value);
    static int32_t zigzagDecode(uint32_t value);

    // Delta encoding: encodes differences between consecutive integers
    static void deltaEncode(const std::vector<int32_t>& input, std::vector<int32_t>& output);
    static void deltaDecode(const std::vector<int32_t>& input, std::vector<int32_t>& output);

    // Google Varint (LEB128) encoding
    static void varintEncode(const std::vector<uint32_t>& input, std::vector<uint8_t>& output);
    static void varintDecode(const std::vector<uint8_t>& input, std::vector<uint32_t>& output);

    // Group Varint encoding (4 integers per group)
    static void groupVarintEncode(const std::vector<uint32_t>& input, std::vector<uint8_t>& output);
    static void groupVarintDecode(const std::vector<uint8_t>& input, std::vector<uint32_t>& output);

    // Utility functions
    static double calculateCompressionRatio(size_t originalSize, size_t compressedSize);
};

#endif // INTEGER_CODEC_H