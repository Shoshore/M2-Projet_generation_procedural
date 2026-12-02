#include "LandPipeline.h"
#include "src/Utils.h"
#include <iostream>

LandPipeline::LandPipeline()
    : omp(OMP()) {}


// TODO : put somehow dict input
std::vector<uint> LandPipeline::generate_land(int R, int nb_atom, const HeightMap& map) {
    radius = R;
    step = radius;
    s = nb_atom;

    extract_patches(map, low_res_patches);

    std::vector<Eigen::VectorXd> vec_coeff;
    size_t lr_size = low_res_patches.size();
    for (size_t p = 0; p < lr_size; p++)
    {
        Eigen::VectorXd coeff;
        // omp.compute_OMP(low_res_patches[p], HERE DICT, nb_atom, coeff);
        vec_coeff.push_back(coeff);
    }
    std::vector<uint> new_heighmap;
    // TODO : with the 1:1 dict multi res give back the new heighmap
    return new_heighmap;
}

void LandPipeline::extract_patches(const HeightMap& map, std::vector<Patch>& patches) {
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

Patch LandPipeline::extract(int cx, int cy, size_t nb_pixels, const HeightMap& map) {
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


void LandPipeline::learning_dic(int R, const HeightMap& map) {
    radius = R;
    step = R;
    hight_res_map = map;
    extract_patches(map, hight_res_patches);
}