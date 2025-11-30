#include "AhoCorasick.h"
#include <iostream>
#include <fstream>
#include <vector>
#include <string>

int main() {
    // 创建AhoCorasick实例，支持忽略大小写
    AhoCorasick ac(true);

    // 加载恶意特征规则
    std::vector<std::string> patterns;
    
    // 这里我们生成2000条模拟的恶意特征
    // 实际应用中应该从文件加载真实的恶意特征
    patterns.push_back("her.exe");
    patterns.push_back("rundll32");
    patterns.push_back("powershell -e");
    patterns.push_back("cmd.exe /c");
    patterns.push_back("wscript.exe");
    patterns.push_back("cscript.exe");
    patterns.push_back("regsvr32.exe");
    patterns.push_back("mshta.exe");
    patterns.push_back("certutil.exe");
    patterns.push_back("bitsadmin.exe");
    
    // 生成更多模拟特征
    for (int i = 10; i < 2000; ++i) {
        patterns.push_back("malware_pattern_" + std::to_string(i));
    }

    // 添加所有模式到AhoCorasick自动机
    for (int i = 0; i < patterns.size(); ++i) {
        ac.addPattern(patterns[i], i);
    }

    // 构建自动机
    ac.build();

    // 测试匹配
    std::string test_text = "This is a test text containing her.exe and powershell -e command, also rundll32 is present.";
    std::vector<std::pair<int, int>> results = ac.match(test_text);

    // 输出匹配结果
    std::cout << "匹配结果：" << std::endl;
    for (auto& result : results) {
        int id = result.first;
        int position = result.second;
        std::cout << "规则ID: " << id << ", 匹配位置: " << position << ", 规则内容: " << patterns[id] << std::endl;
    }

    return 0;
}
