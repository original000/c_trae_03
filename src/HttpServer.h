#ifndef HTTPSERVER_H
#define HTTPSERVER_H

#include "Snowflake.h"
#include <string>

class HttpServer {
public:
    HttpServer(Snowflake& snowflake, int port = 8080);
    ~HttpServer() = default;

    void start();

private:
    Snowflake& snowflake_;
    int port_;
};

#endif // HTTPSERVER_H
