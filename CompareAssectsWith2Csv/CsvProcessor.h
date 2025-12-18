#pragma once

#include <vector>
#include <string>
#include <string_view>
#include <unordered_set>
#include "json.hpp"
#include "Logging.h"

using json = nlohmann::json;

struct Asset {
    std::string asset_name;
    double bb_min_x = 0.0, bb_min_y = 0.0, bb_min_z = 0.0;
    double bb_max_x = 0.0, bb_max_y = 0.0, bb_max_z = 0.0;
    double x = 0.0, y = 0.0, z = 0.0;
};

struct Box {
    double x, y, z;
    double w, h, d;

    bool contains(const Asset& a) const {
        return (a.x >= x - w && a.x <= x + w &&
            a.y >= y - h && a.y <= y + h &&
            a.z >= z - d && a.z <= z + d);
    }

    bool intersects(const Box& other) const {
        return !(other.x - other.w > x + w || other.x + other.w < x - w ||
            other.y - other.h > y + h || other.y + other.h < y - h ||
            other.z - other.d > z + d || other.z + other.d < z - d);
    }
};

class CsvProcessor {
public:
    std::vector<Asset> load_csv(const std::string& filename, Logging& logging);

private:
    std::vector<std::string_view> split_csv_line(
        std::string_view line,
        const std::unordered_set<std::string>& allowed_values,
        Logging& logging
    );

    Asset parse_asset_row(const std::vector<std::string_view>& columns);
};
