#ifndef COMMAND_H
#define COMMAND_H

#include <string>
#include <vector>
#include "Database.h"

// 命令类型枚举
enum class CommandType {
    SET,
    GET,
    DEL,
    HSET,
    HGET,
    LPUSH,
    LRANGE,
    UNKNOWN
};

// 命令参数结构
struct CommandArgs {
    CommandType type;
    std::string key;
    std::string value;
    std::string field;
    int start = 0;
    int stop = 0;
    int expiry = 0;
};

// 命令解析器类
class CommandParser {
public:
    // 解析Redis协议命令
    static CommandArgs parse(const std::string& command);
    
    // 执行命令并返回结果
    static std::string execute(const CommandArgs& args, Database& db);
};

#endif // COMMAND_H
