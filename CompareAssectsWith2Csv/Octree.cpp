#include "Octree.h"
#include "CsvProcessor.h"

Octree::Octree(const Box& boundary) : boundary(boundary) {}

Octree::~Octree() {
    for (int i = 0; i < 8; ++i)
        delete children[i];
}

void Octree::subdivide() {
    double x = boundary.x, y = boundary.y, z = boundary.z;
    double w = boundary.w / 2, h = boundary.h / 2, d = boundary.d / 2;

    children[0] = new Octree(Box{ x - w, y - h, z - d, w, h, d });
    children[1] = new Octree(Box{ x + w, y - h, z - d, w, h, d });
    children[2] = new Octree(Box{ x - w, y + h, z - d, w, h, d });
    children[3] = new Octree(Box{ x + w, y + h, z - d, w, h, d });
    children[4] = new Octree(Box{ x - w, y - h, z + d, w, h, d });
    children[5] = new Octree(Box{ x + w, y - h, z + d, w, h, d });
    children[6] = new Octree(Box{ x - w, y + h, z + d, w, h, d });
    children[7] = new Octree(Box{ x + w, y + h, z + d, w, h, d });

    divided = true;
}

bool Octree::insert(const Asset* asset) {
    if (!boundary.contains(*asset)) return false;

    if (assets.size() < CAPACITY) {
        assets.push_back(asset);
        return true;
    }

    if (!divided) subdivide();

    for (int i = 0; i < 8; ++i)
        if (children[i]->insert(asset)) return true;

    return false;
}

void Octree::query(const Box& range, std::vector<const Asset*>& found) const {
    if (!boundary.intersects(range)) return;

    for (const auto* a : assets)
        if (range.contains(*a)) found.push_back(a);

    if (divided)
        for (int i = 0; i < 8; ++i)
            children[i]->query(range, found);
}

