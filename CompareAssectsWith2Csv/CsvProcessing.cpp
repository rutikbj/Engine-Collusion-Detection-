#include "CsvProcessing.h"
#include <cmath>
#include <unordered_map>
#include <string>
#include <iostream>
#include <sstream>
#include <limits>
#include "Logging.h"
#include "Octree.h"

// Calculate Euclidean distance between two asset positions
inline double euclidean_distance(const Asset& a1, const Asset& a2) {
    return std::sqrt(
        std::pow(a1.x - a2.x, 2) +
        std::pow(a1.y - a2.y, 2) +
        std::pow(a1.z - a2.z, 2)
    );
}

// Determine bounding box around a set of assets
Box compute_bounding_box(const std::vector<const Asset*>& assets) {
    double min_x = assets[0]->x, max_x = assets[0]->x;
    double min_y = assets[0]->y, max_y = assets[0]->y;
    double min_z = assets[0]->z, max_z = assets[0]->z;

    for (const auto* asset : assets) {
        min_x = std::min(min_x, asset->x);
        max_x = std::max(max_x, asset->x);
        min_y = std::min(min_y, asset->y);
        max_y = std::max(max_y, asset->y);
        min_z = std::min(min_z, asset->z);
        max_z = std::max(max_z, asset->z);
    }

    double center_x = (min_x + max_x) / 2;
    double center_y = (min_y + max_y) / 2;
    double center_z = (min_z + max_z) / 2;
    double half_w = (max_x - min_x) / 2 + 1.0;
    double half_h = (max_y - min_y) / 2 + 1.0;
    double half_d = (max_z - min_z) / 2 + 1.0;

    return Box{ center_x, center_y, center_z, half_w, half_h, half_d };
}

// Check if asset bounding box size has changed significantly
bool is_size_changed(double old_min, double old_max, double new_min, double new_max) {
    double old_size = old_max - old_min;
    double new_size = new_max - new_min;
    return std::abs(old_size - new_size) > 0.001 * std::max(1.0, std::abs(old_size));
}

// Finds the closest asset to the target_asset using Octree only.
const Asset* find_closest_asset(const std::vector<const Asset*>& matched_assets, const Asset& target_asset) {
    // Return null if no input assets
    if (matched_assets.empty()) return nullptr;

    // Build the Octree using bounding box of all matched assets
    Octree octree(compute_bounding_box(matched_assets));
    for (const auto* asset : matched_assets) {
        octree.insert(asset);
    }

    // Query the Octree using the full bounding box (to fetch everything it has)
    std::vector<const Asset*> all_assets_in_octree;
    Box full_bounds = compute_bounding_box(matched_assets);
    octree.query(full_bounds, all_assets_in_octree);

    // Handle empty Octree case
    if (all_assets_in_octree.empty()) return nullptr;

    // Search for the nearest asset from the Octree query result
    const Asset* closest = nullptr;
    double min_dist = std::numeric_limits<double>::max();

    for (const auto* asset : all_assets_in_octree) {
        double dist = euclidean_distance(*asset, target_asset);
        if (dist < min_dist) {
            min_dist = dist;
            closest = asset;
        }
    }
    return closest;
}


// Compare one new asset against its closest matching old asset
void compare_single_asset(const Asset& new_asset, const Asset* closest_old, Logging& logging) {
    
    std::ostringstream oss;
    double dist = euclidean_distance(*closest_old, new_asset);


    //check if the size of the asset is been changed
    bool resized =
        is_size_changed(closest_old->bb_min_x, closest_old->bb_max_x, new_asset.bb_min_x, new_asset.bb_max_x) ||
        is_size_changed(closest_old->bb_min_y, closest_old->bb_max_y, new_asset.bb_min_y, new_asset.bb_max_y) ||
        is_size_changed(closest_old->bb_min_z, closest_old->bb_max_z, new_asset.bb_min_z, new_asset.bb_max_z);
    
    //if the asset axis or is been resized 
    if (dist > 0.001 || resized) {
        oss << "[MODIFIED] " << new_asset.asset_name;
        if (dist > 0.001) {
            oss << " moved " << dist << " units ("
                << closest_old->x << "," << closest_old->y << "," << closest_old->z << "), ("
                << new_asset.x << "," << new_asset.y << "," << new_asset.z << ")";
        }
        if (resized) {
            oss << " and was resized";
        }
    }
    else {
        oss << "[UNCHANGED] " << new_asset.asset_name;
    }

    logging.log(oss.str());
    std::cout << oss.str() << '\n';
}

// Main comparison logic between old and new assets
void CsvProcessing::compare_assets(const std::vector<Asset>& old_assets,
    const std::vector<Asset>& new_assets,
    Logging logging)
{
    // Map: asset_name -> list of old asset pointers
    std::unordered_map<std::string, std::vector<const Asset*>> old_map;
    for (const auto& asset : old_assets) {
        old_map[asset.asset_name].push_back(&asset);
    }

    for (const auto& new_asset : new_assets) {
        auto it = old_map.find(new_asset.asset_name);

        if (it != old_map.end()) {
            const auto& matched_old_assets = it->second;
            const Asset* closest_old = nullptr;

            if (matched_old_assets.size() == 1) {
                closest_old = matched_old_assets[0];
            }
            else {
                closest_old = find_closest_asset(matched_old_assets, new_asset);
            }

            if (closest_old) {
                compare_single_asset(new_asset, closest_old, logging);
            }

            // Remove processed old assets
            old_map.erase(it);
        }
        else {
            std::ostringstream oss;
            oss << "[NEW] " << new_asset.asset_name << " added";
            logging.log(oss.str());
            std::cout << oss.str() << '\n';
        }
    }

    // Anything left in old_map wasn't matched → removed
    for (const auto& pair : old_map) {
        const std::string& name = pair.first;
        std::ostringstream oss;
        oss << "[REMOVED] " << name << " was removed";
        logging.log(oss.str());
        std::cout << oss.str() << '\n';
    }

    logging.save_log();
}
