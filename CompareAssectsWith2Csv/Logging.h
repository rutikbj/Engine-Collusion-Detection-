// Logging.h
#pragma once

#include <string>
#include <string_view>
#include <vector>

struct LoggingMessage {
    std::string message;  
};

class Logging {
public:
    std::vector<LoggingMessage> logging_data;

    // Accept string_view to avoid copies if possible
    void log(std::string_view message);
    void save_log();
};
