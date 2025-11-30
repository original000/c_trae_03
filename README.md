# Snowflake ID Generator

A production-grade Snowflake ID generator implemented in C++ with HTTP API support.

## Features

- 41-bit timestamp + 5-bit datacenter + 5-bit worker + 12-bit sequence
- Perfect clock backtracking handling (sleep until clock catches up)
- Thread-safe, supports concurrent ID generation
- HTTP GET /api/nextid → returns JSON {"id":"1837xxxxxxxxxx"}
- Startup environment information printing (g++ version, OS, workerId)
- Zero warnings under Windows + g++

## Requirements

- C++11 or higher
- CMake 3.10 or higher
- Google Test (gtest)
- cpp-httplib

## Installation

1. Install dependencies:
   - Google Test: https://github.com/google/googletest
   - cpp-httplib: https://github.com/yhirose/cpp-httplib

2. Clone the repository:
   ```bash
   git clone <repository-url>
   cd SnowflakeIdGenerator
   ```

3. Build the project:
   ```bash
   mkdir build
   cd build
   cmake ..
   make
   ```

## Usage

### Run the HTTP server

```bash
./snowflake_server
```

The server will start on port 8080 and print environment information:
```
=== Snowflake ID Generator ===
Compiler: g++ 5.4.0
Operating System: Windows
Worker ID: 1
Datacenter ID: 1
HTTP server started on port 8080
```

### Generate ID via HTTP API

```bash
curl http://localhost:8080/api/nextid
```

Response:
```json
{"id":"183746589234567890"}
```

### Run tests

```bash
./snowflake_test
```

## Configuration

Edit `config.json` to set workerId and datacenterId:

```json
{
  "workerId": 1,
  "datacenterId": 1
}
```

## License

MIT
