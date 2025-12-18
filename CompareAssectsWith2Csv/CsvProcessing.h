// CsvProcessing.h
#pragma once

#include "CsvProcessor.h"
#include "Logging.h" 
#include <sstream> 

double euclidean_distance(const Asset& a1, const Asset& a2);

class CsvProcessing {
public:
    std::ostringstream oss;

    void compare_assets(
        const std::vector<Asset>& old_assets,
        const std::vector<Asset>& new_assets,
        const Logging logging
    );
};