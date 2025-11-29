#ifndef ENCRYPTOR_H
#define ENCRYPTOR_H

#include <string>

std::string encrypt(const std::string& text, int shift, const std::string& key);
std::string decrypt(const std::string& encrypted, int shift, const std::string& key);
bool encryptFile(const std::string& inputFile, const std::string& outputFile, int shift, const std::string& key);
bool decryptFile(const std::string& inputFile, const std::string& outputFile, int shift, const std::string& key);

#endif // ENCRYPTOR_H
