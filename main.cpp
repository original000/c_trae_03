#include "IntegerCodec.h"
#include <iostream>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <chrono>
#include <iomanip>

using namespace std;
using namespace chrono;

// Generate random int32 values
vector<int32_t> generateRandomInts(size_t count) {
    vector<int32_t> result(count);
    for (size_t i = 0; i < count; ++i) {
        // Generate random int32: from INT32_MIN to INT32_MAX
        int32_t value = static_cast<int32_t>(rand()) - static_cast<int32_t>(rand());
        result[i] = value;
    }
    return result;
}

// Test Varint encoding/decoding
void testVarint(const vector<int32_t>& input) {
    cout << "\n=== Testing Google Varint (LEB128) ===" << endl;
    
    // Convert to unsigned using ZigZag
    vector<uint32_t> unsignedInput;
    for (int32_t val : input) {
        unsignedInput.push_back(IntegerCodec::zigzagEncode(val));
    }
    
    // Encode
    vector<uint8_t> compressed;
    auto start = high_resolution_clock::now();
    IntegerCodec::varintEncode(unsignedInput, compressed);
    auto end = high_resolution_clock::now();
    auto encodeTime = duration_cast<microseconds>(end - start).count();
    
    // Decode
    vector<uint32_t> decompressedUnsigned;
    start = high_resolution_clock::now();
    IntegerCodec::varintDecode(compressed, decompressedUnsigned);
    end = high_resolution_clock::now();
    auto decodeTime = duration_cast<microseconds>(end - start).count();
    
    // Convert back to signed
    vector<int32_t> decompressed;
    for (uint32_t val : decompressedUnsigned) {
        decompressed.push_back(IntegerCodec::zigzagDecode(val));
    }
    
    // Verify
    bool correct = (input == decompressed);
    
    // Calculate stats
    size_t originalSize = input.size() * sizeof(int32_t);
    size_t compressedSize = compressed.size();
    double ratio = IntegerCodec::calculateCompressionRatio(originalSize, compressedSize);
    
    // Print results
    cout << "Input size: " << originalSize << " bytes" << endl;
    cout << "Compressed size: " << compressedSize << " bytes" << endl;
    cout << "Compression ratio: " << fixed << setprecision(2) << ratio << ":1" << endl;
    cout << "Encode time: " << encodeTime << " us" << endl;
    cout << "Decode time: " << decodeTime << " us" << endl;
    cout << "Correct: " << (correct ? "Yes" : "No") << endl;
}

// Test Group Varint encoding/decoding
void testGroupVarint(const vector<int32_t>& input) {
    cout << "\n=== Testing Group Varint (4 per group) ===" << endl;
    
    // Convert to unsigned using ZigZag
    vector<uint32_t> unsignedInput;
    for (int32_t val : input) {
        unsignedInput.push_back(IntegerCodec::zigzagEncode(val));
    }
    
    // Encode
    vector<uint8_t> compressed;
    auto start = high_resolution_clock::now();
    IntegerCodec::groupVarintEncode(unsignedInput, compressed);
    auto end = high_resolution_clock::now();
    auto encodeTime = duration_cast<microseconds>(end - start).count();
    
    // Decode
    vector<uint32_t> decompressedUnsigned;
    start = high_resolution_clock::now();
    IntegerCodec::groupVarintDecode(compressed, decompressedUnsigned);
    end = high_resolution_clock::now();
    auto decodeTime = duration_cast<microseconds>(end - start).count();
    
    // Convert back to signed
    vector<int32_t> decompressed;
    for (uint32_t val : decompressedUnsigned) {
        decompressed.push_back(IntegerCodec::zigzagDecode(val));
    }
    
    // Truncate if needed (Group Varint pads to 4 elements)
    if (decompressed.size() > input.size()) {
        decompressed.resize(input.size());
    }
    
    // Verify
    bool correct = (input == decompressed);
    
    // Calculate stats
    size_t originalSize = input.size() * sizeof(int32_t);
    size_t compressedSize = compressed.size();
    double ratio = IntegerCodec::calculateCompressionRatio(originalSize, compressedSize);
    
    // Print results
    cout << "Input size: " << originalSize << " bytes" << endl;
    cout << "Compressed size: " << compressedSize << " bytes" << endl;
    cout << "Compression ratio: " << fixed << setprecision(2) << ratio << ":1" << endl;
    cout << "Encode time: " << encodeTime << " us" << endl;
    cout << "Decode time: " << decodeTime << " us" << endl;
    cout << "Correct: " << (correct ? "Yes" : "No") << endl;
}

// Test Delta + Varint encoding/decoding
void testDeltaVarint(const vector<int32_t>& input) {
    cout << "\n=== Testing Delta + Varint ===" << endl;
    
    // Delta encode
    vector<int32_t> deltaEncoded;
    IntegerCodec::deltaEncode(input, deltaEncoded);
    
    // Convert to unsigned using ZigZag
    vector<uint32_t> unsignedInput;
    for (int32_t val : deltaEncoded) {
        unsignedInput.push_back(IntegerCodec::zigzagEncode(val));
    }
    
    // Varint encode
    vector<uint8_t> compressed;
    auto start = high_resolution_clock::now();
    IntegerCodec::varintEncode(unsignedInput, compressed);
    auto end = high_resolution_clock::now();
    auto encodeTime = duration_cast<microseconds>(end - start).count();
    
    // Varint decode
    vector<uint32_t> decompressedUnsigned;
    IntegerCodec::varintDecode(compressed, decompressedUnsigned);
    
    // Convert back to signed
    vector<int32_t> deltaDecoded;
    for (uint32_t val : decompressedUnsigned) {
        deltaDecoded.push_back(IntegerCodec::zigzagDecode(val));
    }
    
    // Delta decode
    vector<int32_t> decompressed;
    start = high_resolution_clock::now();
    IntegerCodec::deltaDecode(deltaDecoded, decompressed);
    end = high_resolution_clock::now();
    auto decodeTime = duration_cast<microseconds>(end - start).count();
    
    // Verify
    bool correct = (input == decompressed);
    
    // Calculate stats
    size_t originalSize = input.size() * sizeof(int32_t);
    size_t compressedSize = compressed.size();
    double ratio = IntegerCodec::calculateCompressionRatio(originalSize, compressedSize);
    
    // Print results
    cout << "Input size: " << originalSize << " bytes" << endl;
    cout << "Compressed size: " << compressedSize << " bytes" << endl;
    cout << "Compression ratio: " << fixed << setprecision(2) << ratio << ":1" << endl;
    cout << "Encode time: " << encodeTime << " us" << endl;
    cout << "Decode time: " << decodeTime << " us" << endl;
    cout << "Correct: " << (correct ? "Yes" : "No") << endl;
}

// Test Delta + Group Varint encoding/decoding
void testDeltaGroupVarint(const vector<int32_t>& input) {
    cout << "\n=== Testing Delta + Group Varint ===" << endl;
    
    // Delta encode
    vector<int32_t> deltaEncoded;
    IntegerCodec::deltaEncode(input, deltaEncoded);
    
    // Convert to unsigned using ZigZag
    vector<uint32_t> unsignedInput;
    for (int32_t val : deltaEncoded) {
        unsignedInput.push_back(IntegerCodec::zigzagEncode(val));
    }
    
    // Group Varint encode
    vector<uint8_t> compressed;
    auto start = high_resolution_clock::now();
    IntegerCodec::groupVarintEncode(unsignedInput, compressed);
    auto end = high_resolution_clock::now();
    auto encodeTime = duration_cast<microseconds>(end - start).count();
    
    // Group Varint decode
    vector<uint32_t> decompressedUnsigned;
    IntegerCodec::groupVarintDecode(compressed, decompressedUnsigned);
    
    // Convert back to signed
    vector<int32_t> deltaDecoded;
    for (uint32_t val : decompressedUnsigned) {
        deltaDecoded.push_back(IntegerCodec::zigzagDecode(val));
    }
    
    // Delta decode
    vector<int32_t> decompressed;
    start = high_resolution_clock::now();
    IntegerCodec::deltaDecode(deltaDecoded, decompressed);
    end = high_resolution_clock::now();
    auto decodeTime = duration_cast<microseconds>(end - start).count();
    
    // Truncate if needed
    if (decompressed.size() > input.size()) {
        decompressed.resize(input.size());
    }
    
    // Verify
    bool correct = (input == decompressed);
    
    // Calculate stats
    size_t originalSize = input.size() * sizeof(int32_t);
    size_t compressedSize = compressed.size();
    double ratio = IntegerCodec::calculateCompressionRatio(originalSize, compressedSize);
    
    // Print results
    cout << "Input size: " << originalSize << " bytes" << endl;
    cout << "Compressed size: " << compressedSize << " bytes" << endl;
    cout << "Compression ratio: " << fixed << setprecision(2) << ratio << ":1" << endl;
    cout << "Encode time: " << encodeTime << " us" << endl;
    cout << "Decode time: " << decodeTime << " us" << endl;
    cout << "Correct: " << (correct ? "Yes" : "No") << endl;
}

int main() {
    // Seed random number generator
    srand(static_cast<unsigned int>(time(nullptr)));
    
    // Generate test data: 10,000 random int32 values
    const size_t numInts = 10000;
    vector<int32_t> input = generateRandomInts(numInts);
    
    cout << "Testing integer compression codecs with " << numInts << " random int32 values" << endl;
    cout << "Original data size: " << input.size() * sizeof(int32_t) << " bytes" << endl;
    
    // Run tests
    testVarint(input);
    testGroupVarint(input);
    testDeltaVarint(input);
    testDeltaGroupVarint(input);
    
    cout << "\n=== All tests completed ===" << endl;
    
    return 0;
}
