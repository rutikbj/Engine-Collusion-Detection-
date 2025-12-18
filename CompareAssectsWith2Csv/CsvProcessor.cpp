#include "CsvProcessor.h"
#include <sstream>
#include <fstream>
#include <iostream>
#include <string_view>
#include <charconv>
#include <unordered_set>

// Load allowed values from JSON config
std::unordered_set<std::string> load_allowed_values() {
    std::ifstream file("NamingConventionConfig.json");
    std::unordered_set<std::string> allowed_values;

    if (!file.is_open()) {
        std::cerr << "Could not open JSON file.\n";
        return allowed_values;
    }

    json data;
    file >> data;

    for (const auto& component : data["NamingConvention"]["Components"]) {
        if (component.contains("AllowedValues")) {
            for (const auto& val : component["AllowedValues"]) {
                allowed_values.insert(val.get<std::string>());
            }
        }
    }

    return allowed_values;
}

// Parse coordinates from a space-separated string_view
static std::vector<double> parse_position_string(std::string_view view) {
    std::vector<double> coords;
    coords.reserve(3);

    size_t start = 0;
    while (start < view.size()) {
        size_t end = view.find(' ', start);
        if (end == std::string_view::npos) end = view.size();

        std::string_view token = view.substr(start, end - start);
        if (!token.empty()) {
            double value = 0.0;
            auto [ptr, ec] = std::from_chars(token.data(), token.data() + token.size(), value);
            coords.push_back(ec == std::errc() ? value : 0.0);
        }

        start = end + 1;
    }

    return coords;
}

// Split CSV line and validate asset name
std::vector<std::string_view> CsvProcessor::split_csv_line(std::string_view line, const std::unordered_set<std::string>& allowed_values, Logging& logging) {
    std::vector<std::string_view> result;
    size_t start = 0;
    bool inside_quotes = false;

    for (size_t i = 0; i < line.size(); ++i) {
        if (line[i] == '"') {
            inside_quotes = !inside_quotes;
        }
        else if (line[i] == ',' && !inside_quotes) {
            result.emplace_back(line.substr(start, i - start));
            start = i + 1;
        }
    }
    result.emplace_back(line.substr(start));

    if (result.empty()) return {};

    const std::string_view& asset_name = result[0];
    for (const auto& allowed : allowed_values) {
        if (asset_name.find(allowed) != std::string_view::npos)
            return result;
    }

    std::string log_msg;
    log_msg.reserve(100);
    log_msg += "[SKIPPING] '";
    log_msg += asset_name;
    log_msg += "' does not match any allowed values.";

    std::cout << log_msg << '\n';
    logging.log(log_msg);
    return {};
}

// Convert CSV row to Asset
Asset CsvProcessor::parse_asset_row(const std::vector<std::string_view>& columns) {
    Asset asset;
    asset.asset_name = std::string(columns[0]);

    auto min_coords = parse_position_string(columns[1].substr(6));
    auto max_coords = parse_position_string(columns[2].substr(6));
    auto pos_coords = parse_position_string(columns[3].substr(9));

    if (min_coords.size() > 0) asset.bb_min_x = min_coords[0];
    if (min_coords.size() > 1) asset.bb_min_y = min_coords[1];
    if (min_coords.size() > 2) asset.bb_min_z = min_coords[2];

    if (max_coords.size() > 0) asset.bb_max_x = max_coords[0];
    if (max_coords.size() > 1) asset.bb_max_y = max_coords[1];
    if (max_coords.size() > 2) asset.bb_max_z = max_coords[2];

    if (pos_coords.size() > 0) asset.x = pos_coords[0];
    if (pos_coords.size() > 1) asset.y = pos_coords[1];
    if (pos_coords.size() > 2) asset.z = pos_coords[2];

    return asset;
}

// Load assets from CSV
std::vector<Asset> CsvProcessor::load_csv(const std::string& filename, Logging& logging) {
    std::vector<Asset> assets;
    std::ifstream file(filename);
    std::string raw_line;

    if (!file.is_open()) {
        std::cout << "Could not open CSV file.\n";
        return assets;
    }

    // Skip header
    if (!std::getline(file, raw_line) || raw_line.empty()) {
        std::cout << "No content in CSV file.\n";
        return assets;
    }

    const auto allowed_values = load_allowed_values();

    while (std::getline(file, raw_line)) {
        std::string_view line(raw_line);
        if (line.empty() || line.front() == '#') continue;

        auto columns = split_csv_line(line, allowed_values, logging);
        if (columns.size() < 4) {
            std::cout << "[SKIP] Malformed row\n";
            continue;
        }

        assets.emplace_back(parse_asset_row(columns));
    }

    return assets;
}
