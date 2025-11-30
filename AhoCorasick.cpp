#include "AhoCorasick.h"

AhoCorasick::AhoCorasick(bool case_insensitive) : case_insensitive(case_insensitive) {
    nodes.push_back(new AhoNode());
}

AhoCorasick::~AhoCorasick() {
    for (AhoNode* node : nodes) {
        delete node;
    }
}

char AhoCorasick::toLower(char c) const {
    if (case_insensitive && c >= 'A' && c <= 'Z') {
        return c + ('a' - 'A');
    }
    return c;
}

void AhoCorasick::addPattern(const std::string& pattern, int id) {
    int current = 0;
    for (char ch : pattern) {
        char c = toLower(ch);
        if (nodes[current]->children.find(c) == nodes[current]->children.end()) {
            nodes.push_back(new AhoNode());
            nodes[current]->children[c] = nodes.size() - 1;
        }
        current = nodes[current]->children[c];
    }
    nodes[current]->outputs.push_back(id);
}

void AhoCorasick::build() {
    std::queue<int> q;
    AhoNode* root = nodes[0];
    root->fail = 0;

    for (auto& pair : root->children) {
        int child = pair.second;
        nodes[child]->fail = 0;
        q.push(child);
    }

    while (!q.empty()) {
        int current = q.front();
        q.pop();
        AhoNode* current_node = nodes[current];

        for (auto& pair : current_node->children) {
            char c = pair.first;
            int child = pair.second;
            int fail_node = current_node->fail;

            while (fail_node != 0 && nodes[fail_node]->children.find(c) == nodes[fail_node]->children.end()) {
                fail_node = nodes[fail_node]->fail;
            }

            if (nodes[fail_node]->children.find(c) != nodes[fail_node]->children.end() && nodes[fail_node]->children[c] != child) {
                fail_node = nodes[fail_node]->children[c];
            }

            nodes[child]->fail = fail_node;
            AhoNode* fail_node_ptr = nodes[fail_node];
            nodes[child]->outputs.insert(nodes[child]->outputs.end(), fail_node_ptr->outputs.begin(), fail_node_ptr->outputs.end());
            q.push(child);
        }
    }
}

std::vector<std::pair<int, int>> AhoCorasick::match(const std::string& text) const {
    std::vector<std::pair<int, int>> results;
    int current = 0;

    for (int i = 0; i < text.size(); ++i) {
        char c = toLower(text[i]);
        AhoNode* current_node = nodes[current];

        while (current != 0 && current_node->children.find(c) == current_node->children.end()) {
            current = current_node->fail;
            current_node = nodes[current];
        }

        if (current_node->children.find(c) != current_node->children.end()) {
            current = current_node->children[c];
        }

        if (!nodes[current]->outputs.empty()) {
            for (int id : nodes[current]->outputs) {
                results.emplace_back(id, i);
            }
        }
    }

    return results;
}
