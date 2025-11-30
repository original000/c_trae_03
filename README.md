# 高性能短链接服务后端系统

一个使用C++17实现的高性能短链接服务后端系统，支持5000+ QPS。

## 技术栈

- **C++17**：核心开发语言
- **CMake**：项目构建工具
- **cpp-httplib**：HTTP服务器库（单文件头）
- **SQLite3**：数据库
- **LRU缓存**：基于std::list和std::unordered_map实现
- **线程池**：固定16线程

## 工程结构

```
.
├── CMakeLists.txt
├── README.md
└── src/
    ├── cache/
    │   └── LRUCache.h
    ├── main.cpp
    ├── model/
    │   ├── ShortLink.h
    │   └── Stats.h
    ├── server/
    │   ├── HttpServer.h
    │   └── HttpServer.cpp
    ├── service/
    │   ├── ShortenService.h
    │   └── ShortenService.cpp
    ├── storage/
    │   ├── SqliteStorage.h
    │   └── SqliteStorage.cpp
    └── utils/
        ├── Config.h
        └── Logger.h
```

## 接口说明

### 1. 创建短链接

**POST** `/api/v1/shorten`

**请求参数**：
```json
{
  "long_url": "https://example.com/very/long/url",
  "custom_alias": "myalias",
  "expire_seconds": 3600
}
```

**响应**：
```json
{
  "id": 123,
  "short_code": "abc123",
  "short_url": "http://localhost:8080/s/abc123",
  "long_url": "https://example.com/very/long/url"
}
```

### 2. 短链接重定向

**GET** `/s/{code}`

**响应**：302重定向到原始URL

### 3. 获取链接统计信息

**GET** `/api/v1/links/{id}/stats`

**响应**：
```json
{
  "id": 123,
  "short_code": "abc123",
  "long_url": "https://example.com/very/long/url",
  "custom_alias": "myalias",
  "created_at": "2023-01-01 12:00:00",
  "expire_at": "2023-01-01 13:00:00",
  "disabled": false,
  "total_accesses": 100,
  "recent_accesses": [
    {
      "ip": "127.0.0.1",
      "user_agent": "Mozilla/5.0",
      "accessed_at": "2023-01-01 12:30:00"
    }
  ]
}
```

### 4. 禁用链接

**POST** `/api/v1/links/{id}/disable`

**响应**：
```json
{
  "success": true,
  "message": "Link disabled successfully"
}
```

## 构建和运行

### 1. 安装依赖

- CMake 3.10+
- C++17编译器
- SQLite3

### 2. 构建项目

```bash
mkdir build
cd build
cmake ..
make
```

### 3. 运行服务

```bash
./shortener
```

服务将在 `http://0.0.0.0:8080` 启动。

## 性能优化

- **跳转接口先查LRU缓存，再查数据库**
- **所有数据库操作使用预编译语句**
- **线程安全：缓存和数据库连接池使用mutex保护**
- **日志使用异步队列和后台线程落盘**

## 数据库设计

### links表

| 字段名       | 类型     | 说明                     |
|--------------|----------|--------------------------|
| id           | INTEGER  | 主键，自增ID             |
| short_code   | TEXT     | 短码，唯一               |
| long_url     | TEXT     | 原始URL                  |
| custom_alias | TEXT     | 自定义别名               |
| created_at   | DATETIME | 创建时间                 |
| expire_at    | DATETIME | 过期时间                 |
| disabled     | INTEGER  | 是否禁用（0: 启用，1: 禁用） |

### access_logs表

| 字段名       | 类型     | 说明                     |
|--------------|----------|--------------------------|
| id           | INTEGER  | 主键，自增ID             |
| link_id      | INTEGER  | 链接ID，外键              |
| ip           | TEXT     | 访问IP                   |
| user_agent   | TEXT     | 用户代理                 |
| accessed_at  | DATETIME | 访问时间                 |
