# MiniRedis - 迷你类Redis内存数据库

一个在Windows + g++环境下实现的迷你类Redis内存数据库，支持基本的Redis命令和HTTP接口访问。

## 功能特性

- **核心存储**：使用unordered_map + variant实现多种数据类型存储
- **命令支持**：SET、GET、DEL、HSET、HGET、LPUSH、LRANGE
- **AOF持久化**：每秒fsync一次，启动自动加载
- **HTTP接口**：使用简单的HTTP API访问数据库
- **跨平台**：支持Windows和Linux/Unix系统

## 项目结构

```
├── CMakeLists.txt          # CMake构建配置
├── main.cpp                # 主程序入口
├── test.cpp                # 测试程序
├── demo.txt                # 演示命令
└── src/                    # 源代码目录
    ├── Database.h/cpp      # 核心数据库实现
    ├── Command.h/cpp       # 命令解析器
    ├── AofPersistence.h/cpp # AOF持久化实现
    └── HttpServer.h/cpp    # HTTP服务器实现
```

## 编译和运行

### 编译

1. 创建构建目录：
```bash
mkdir build
cd build
```

2. 运行CMake生成Makefile：
```bash
cmake ..
```

3. 编译项目：
```bash
make
```

### 运行

1. 启动服务器：
```bash
./miniredis
```

2. 运行测试程序：
```bash
./test_miniredis
```

## 使用方法

### HTTP接口

使用curl命令测试HTTP接口：

1. 设置键值对：
```bash
curl "http://localhost:8080/cmd?cmd=SET%20name%20John"
```

2. 获取键值：
```bash
curl "http://localhost:8080/cmd?cmd=GET%20name"
```

3. 设置哈希表：
```bash
curl "http://localhost:8080/cmd?cmd=HSET%20user%20age%2025"
```

4. 获取哈希表字段：
```bash
curl "http://localhost:8080/cmd?cmd=HGET%20user%20age"
```

5. 插入列表元素：
```bash
curl "http://localhost:8080/cmd?cmd=LPUSH%20numbers%201"
curl "http://localhost:8080/cmd?cmd=LPUSH%20numbers%202"
curl "http://localhost:8080/cmd?cmd=LPUSH%20numbers%203"
```

6. 获取列表所有元素：
```bash
curl "http://localhost:8080/cmd?cmd=LRANGE%20numbers%200%20-1"
```

7. 删除键：
```bash
curl "http://localhost:8080/cmd?cmd=DEL%20name"
```

### AOF持久化

服务器启动时会自动加载`aof.appendonly`文件中的命令，恢复数据库状态。

## 技术栈

- C++11
- CMake
- Socket编程
- 多线程

## 许可证

MIT
