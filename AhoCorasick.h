#ifndef AHO_CORASICK_H
#define AHO_CORASICK_H

#include <vector>
#include <string>
#include <unordered_map>
#include <queue>
#include <algorithm>

struct AhoNode {
    std::unordered_map<char, int> children;
    int fail;
    std::vector<int> outputs;
    AhoNode() : fail(-1) {}
};

class AhoCorasick {
public:
    AhoCorasick(bool case_insensitive = false);
    ~AhoCorasick();
    void addPattern(const std::string& pattern, int id);
    void build();
    std::vector<std::pair<int, int>> match(const std::string& text) const;

private:
    std::vector<AhoNode*> nodes;
    bool case_insensitive;
    char toLower(char c) const;
};

#endif // AHO_CORASICK_H
