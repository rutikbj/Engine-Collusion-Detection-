#pragma once

#include <vector>
#include <string>
#include "CsvProcessor.h"

class Octree {
    static const int CAPACITY = 4;
    Box boundary;
    std::vector<const Asset*> assets;
    bool divided = false;
    Octree* children[8] = { nullptr };

public:
    explicit Octree(const Box& boundary);
    ~Octree();

    bool insert(const Asset* asset);
    void query(const Box& range, std::vector<const Asset*>& found) const;

private:
    void subdivide();
};

