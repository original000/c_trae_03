#include "Encryptor.h"
#include <iostream>
#include <string>

int main() {
    std::string original = "Hello, World! 123";
    int shift = 3;
    std::string key = "mypassword";

    std::string encrypted = encrypt(original, shift, key);
    std::string decrypted = decrypt(encrypted, shift, key);

    std::cout << "Original: " << original << std::endl;
    std::cout << "Encrypted: " << encrypted << std::endl;
    std::cout << "Decrypted: " << decrypted << std::endl;

    if (original == decrypted) {
        std::cout << "Test passed: Encryption and decryption are working correctly." << std::endl;
        return 0;
    } else {
        std::cout << "Test failed: Encryption and decryption are not working correctly." << std::endl;
        return 1;
    }
}
