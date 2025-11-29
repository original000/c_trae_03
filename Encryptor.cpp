#include "Encryptor.h"
#include <fstream>
#include <iostream>

std::string encrypt(const std::string& text, int shift, const std::string& key) {
    std::string result;
    int keyLength = key.length();
    for (size_t i = 0; i < text.length(); ++i) {
        char c = text[i];
        if (isalpha(c)) {
            char base = islower(c) ? 'a' : 'A';
            c = base + (c - base + shift) % 26;
        }
        if (keyLength > 0) {
            c ^= key[i % keyLength];
        }
        result += c;
    }
    return result;
}

std::string decrypt(const std::string& encrypted, int shift, const std::string& key) {
    std::string result;
    int keyLength = key.length();
    for (size_t i = 0; i < encrypted.length(); ++i) {
        char c = encrypted[i];
        if (keyLength > 0) {
            c ^= key[i % keyLength];
        }
        if (isalpha(c)) {
            char base = islower(c) ? 'a' : 'A';
            c = base + (c - base - shift + 26) % 26;
        }
        result += c;
    }
    return result;
}

bool encryptFile(const std::string& inputFile, const std::string& outputFile, int shift, const std::string& key) {
    std::ifstream inFile(inputFile.c_str(), std::ios::binary);
    if (!inFile) {
        std::cerr << "Error: Could not open input file: " << inputFile << std::endl;
        return false;
    }

    std::string text((std::istreambuf_iterator<char>(inFile)), std::istreambuf_iterator<char>());
    inFile.close();

    std::string encrypted = encrypt(text, shift, key);

    std::ofstream outFile(outputFile.c_str(), std::ios::binary);
    if (!outFile) {
        std::cerr << "Error: Could not open output file: " << outputFile << std::endl;
        return false;
    }

    outFile << encrypted;
    outFile.close();

    return true;
}

bool decryptFile(const std::string& inputFile, const std::string& outputFile, int shift, const std::string& key) {
    std::ifstream inFile(inputFile.c_str(), std::ios::binary);
    if (!inFile) {
        std::cerr << "Error: Could not open input file: " << inputFile << std::endl;
        return false;
    }

    std::string encrypted((std::istreambuf_iterator<char>(inFile)), std::istreambuf_iterator<char>());
    inFile.close();

    std::string decrypted = decrypt(encrypted, shift, key);

    std::ofstream outFile(outputFile.c_str(), std::ios::binary);
    if (!outFile) {
        std::cerr << "Error: Could not open output file: " << outputFile << std::endl;
        return false;
    }

    outFile << decrypted;
    outFile.close();

    return true;
}
