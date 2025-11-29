#include "Encryptor.h"
#include <iostream>
#include <string>

int main() {
    char mode;
    std::string inputFile, outputFile, key;
    int shift;

    std::cout << "Enter mode (e for encrypt, d for decrypt): ";
    std::cin >> mode;
    std::cin.ignore(); // 忽略输入缓冲区中的换行符

    std::cout << "Enter input file path: ";
    std::getline(std::cin, inputFile);

    std::cout << "Enter output file path: ";
    std::getline(std::cin, outputFile);

    std::cout << "Enter shift value (1-25): ";
    std::cin >> shift;
    std::cin.ignore(); // 忽略输入缓冲区中的换行符

    std::cout << "Enter key (leave empty for default 'secret'): ";
    std::getline(std::cin, key);
    if (key.empty()) {
        key = "secret";
    }

    bool success;
    if (mode == 'e' || mode == 'E') {
        success = encryptFile(inputFile, outputFile, shift, key);
        if (success) {
            std::cout << "Encryption complete: " << inputFile.size() << " chars processed" << std::endl;
        }
    } else if (mode == 'd' || mode == 'D') {
        success = decryptFile(inputFile, outputFile, shift, key);
        if (success) {
            std::cout << "Decryption complete: " << inputFile.size() << " chars processed" << std::endl;
        }
    } else {
        std::cerr << "Error: Invalid mode. Please enter 'e' or 'd'." << std::endl;
        return 1;
    }

    if (!success) {
        return 1;
    }

    return 0;
}
