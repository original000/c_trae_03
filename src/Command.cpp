#include "Command.h"
#include <sstream>
#include <algorithm>
#include <iterator>
#include <iostream>

CommandArgs CommandParser::parse(const std::string& command) {
    std::istringstream iss(command);
    std::vector<std::string> tokens;
    std::copy(std::istream_iterator<std::string>(iss),
              std::istream_iterator<std::string>(),
              std::back_inserter(tokens));
    
    if (tokens.empty()) {
        CommandArgs args;
        args.type = CommandType::UNKNOWN;
        return args;
    }
    
    CommandArgs args;
    std::string cmd = tokens[0];
    std::transform(cmd.begin(), cmd.end(), cmd.begin(), ::toupper);
    
    if (cmd == "SET") {
        if (tokens.size() < 3) {
            args.type = CommandType::UNKNOWN;
            return args;
        }
        args.type = CommandType::SET;
        args.key = tokens[1];
        args.value = tokens[2];
        
        // 检查是否有EX参数
        for (size_t i = 3; i < tokens.size(); ++i) {
            if (tokens[i] == "EX" && i + 1 < tokens.size()) {
                try {
                    args.expiry = std::stoi(tokens[i + 1]);
                } catch (...) {
                    args.type = CommandType::UNKNOWN;
                    return args;
                }
                break;
            }
        }
    } else if (cmd == "GET") {
        if (tokens.size() != 2) {
            args.type = CommandType::UNKNOWN;
            return args;
        }
        args.type = CommandType::GET;
        args.key = tokens[1];
    } else if (cmd == "DEL") {
        if (tokens.size() != 2) {
            args.type = CommandType::UNKNOWN;
            return args;
        }
        args.type = CommandType::DEL;
        args.key = tokens[1];
    } else if (cmd == "HSET") {
        if (tokens.size() != 4) {
            args.type = CommandType::UNKNOWN;
            return args;
        }
        args.type = CommandType::HSET;
        args.key = tokens[1];
        args.field = tokens[2];
        args.value = tokens[3];
    } else if (cmd == "HGET") {
        if (tokens.size() != 3) {
            args.type = CommandType::UNKNOWN;
            return args;
        }
        args.type = CommandType::HGET;
        args.key = tokens[1];
        args.field = tokens[2];
    } else if (cmd == "LPUSH") {
        if (tokens.size() != 3) {
            args.type = CommandType::UNKNOWN;
            return args;
        }
        args.type = CommandType::LPUSH;
        args.key = tokens[1];
        args.value = tokens[2];
    } else if (cmd == "LRANGE") {
        if (tokens.size() != 4) {
            args.type = CommandType::UNKNOWN;
            return args;
        }
        args.type = CommandType::LRANGE;
        args.key = tokens[1];
        try {
            args.start = std::stoi(tokens[2]);
            args.stop = std::stoi(tokens[3]);
        } catch (...) {
            args.type = CommandType::UNKNOWN;
            return args;
        }
    } else {
        args.type = CommandType::UNKNOWN;
    }
    
    return args;
}

std::string CommandParser::execute(const CommandArgs& args, Database& db) {
    switch (args.type) {
        case CommandType::SET:
            db.set(args.key, args.value, args.expiry);
            return "OK";
        
        case CommandType::GET: {
            std::string* val = db.get(args.key);
            if (val) {
                return *val;
            } else {
                return "(nil)";
            }
        }
        
        case CommandType::DEL:
            db.del(args.key);
            return "(integer) 1";
        
        case CommandType::HSET:
            db.hset(args.key, args.field, args.value);
            return "(integer) 1";
        
        case CommandType::HGET: {
            std::string* val = db.hget(args.key, args.field);
            if (val) {
                return *val;
            } else {
                return "(nil)";
            }
        }
        
        case CommandType::LPUSH:
            db.lpush(args.key, args.value);
            return "(integer) 1";
        
        case CommandType::LRANGE: {
            std::vector<std::string>* val = db.lrange(args.key, args.start, args.stop);
            if (val) {
                std::string result;
                for (size_t i = 0; i < val->size(); ++i) {
                    result += "\"" + (*val)[i] + "\"";
                    if (i < val->size() - 1) {
                        result += ", ";
                    }
                }
                return "[" + result + "]";
            } else {
                return "(nil)";
            }
        }
        
        default:
            return "-ERR unknown command";
    }
}
