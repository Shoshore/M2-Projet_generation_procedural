#include "LandPipeline.h"
#include "src/Utils.h"
#include <iostream>

LandPipeline::LandPipeline(const std::string& hight_res_filename, const std::string& low_res_filename)
    : hight_res_map(hight_res_filename), low_res_map(low_res_filename), omp(OMP()) {}


void LandPipeline::generate_land(int R, int nb_atom) {
    radius = R;
    step = radius;
    s = nb_atom;

    extract_patches("low");
    extract_patches("hight");
}

void LandPipeline::extract_patches(std::string mode) {

    HeightMap& map = (mode == "low") ? low_res_map : hight_res_map;
    std::vector<Patch>& patches = (mode == "low") ? low_res_patches : hight_res_patches;

    patches.clear();
    patches.reserve(size_t(map.width / step + 1) * (map.height / step + 1));

    int max_height = map.height - radius;
    int max_width = map.width - radius;

    size_t nb_pixels = 0;
    for (int dy = -radius; dy <= radius; dy++)
        for (int dx = -radius; dx <= radius; dx++)
            if (dx * dx + dy * dy <= radius * radius)
                nb_pixels++;

    for (int cy = radius; cy < max_height; cy += step)
        for (int cx = radius; cx < max_width; cx += step)
            patches.push_back(extract(cx, cy, nb_pixels, map));
}

Patch LandPipeline::extract(int cx, int cy, size_t nb_pixels, HeightMap& map) {
        Patch p;
        p.cx = cx;
        p.cy = cy;
        p.Ti.resize(nb_pixels);

        double sum = 0;
        int count = 0;
        int i = 0;
        for (int dy = -radius; dy <= radius; dy++)
            for (int dx = -radius; dx <= radius; dx++) {
                if (dx * dx + dy * dy <= radius * radius) {
                    int val = map.at(cx + dx, cy + dy);
                    sum += val;
                    p.Ti(i) = val;
                    i++;
                    count++;
                }
            }
        double mean = double(sum / count);
        p.Ti.array() -= mean;
        double norm = p.Ti.norm();
        if (norm > 1e-12)
            p.Ti /= norm;
        p.norm = norm;
        return p;
}