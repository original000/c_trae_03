#include "HttpServer.h"
#include <httplib.h>
#include <iostream>

HttpServer::HttpServer(Snowflake& snowflake, int port)
    : snowflake_(snowflake), port_(port) {
}

void HttpServer::start() {
    httplib::Server server;

    server.Get("/api/nextid", [this](const httplib::Request& req, httplib::Response& res) {
        try {
            uint64_t id = snowflake_.nextId();
            res.set_content("{\"id\":\"" + std::to_string(id) + "\"}", "application/json");
        } catch (const std::exception& e) {
            res.status = 500;
            res.set_content("{\"error\":\"" + std::string(e.what()) + "\"}", "application/json");
        }
    });

    std::cout << "HTTP server started on port " << port_ << std::endl;
    server.listen("0.0.0.0", port_);
}
