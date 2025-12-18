// Logging.cpp
#include "Logging.h"
#include <fstream>
#include <iostream>
#include <chrono>
#include <iomanip>
#include <ctime>


void Logging::log(std::string_view message) {
    // Convert string_view to string once during push
    logging_data.push_back({ std::string(message) });
}
std::string current_datetime() {
    auto now = std::chrono::system_clock::now();
    std::time_t now_c = std::chrono::system_clock::to_time_t(now);

    std::tm local_tm;
#ifdef _MSC_VER
    // Safe version for MSVC
    localtime_s(&local_tm, &now_c);
#else
    // Safe version for GCC/Clang
    local_tm = *std::localtime(&now_c);
#endif

    std::ostringstream oss;
    oss << std::put_time(&local_tm, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

#include <filesystem>  // C++17 required

void Logging::save_log() {
    // Ensure logs directory exists
    std::filesystem::create_directories("logs");

    // Create a filename-safe version of the current timestamp
    std::string timestamp = current_datetime(); 
    for (char& c : timestamp) {
        if (c == ':' || c == ' ') c = '_'; 
    }

    std::string filename = "logs/" + timestamp + "_log.txt";
    std::ofstream file(filename);

    if (!file.is_open()) {
        std::cerr << "Failed to open " << filename << " for writing\n";
        return;
    }

    for (const auto& entry : logging_data) {
        file << "[" <<timestamp<< "] " << entry.message << '\n';
    }

    std::cout << "Logs saved to " << filename << '\n';
}
