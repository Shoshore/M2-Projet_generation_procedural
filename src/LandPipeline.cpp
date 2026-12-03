#include "LandPipeline.h"
#include "src/Utils.h"
#include <iostream>

LandPipeline::LandPipeline() : omp(OMP()) {}

// TODO : put somehow dict input
std::vector<uint> LandPipeline::generate_land(int R, int nb_atom,
                                              const HeightMap &map) {
    radius = R;
    step = radius;
    s = nb_atom;

    extract_patches(map, low_res_patches);

    std::vector<Eigen::VectorXd> vec_coeff;
    size_t lr_size = low_res_patches.size();
    for (size_t p = 0; p < lr_size; p++) {
        Eigen::VectorXd coeff;
        // omp.compute_OMP(low_res_patches[p], HERE DICT, nb_atom, coeff);
        vec_coeff.push_back(coeff);
    }
    std::vector<uint> new_heighmap;
    // TODO : with the 1:1 dict multi res give back the new heighmap
    return new_heighmap;
}

Patch LandPipeline::extract(const HeightMap &map, int cx, int cy,
                            const Order &orders) const {
    Patch p;
    p.cx = cx;
    p.cy = cy;
    p.Ti.resize(orders.size());

    double sum = 0;
    for (size_t i = 0; i < orders.size(); i++) {
        double val = map.at(cx + orders[i].first, cy + orders[i].second);
        p.Ti(i) = val;
        sum += val;
    }

    p.zi = sum / orders.size();
    p.Ti.array() -= p.zi;
    p.norm = p.Ti.norm();
    if (p.norm > 1e-12)
        p.Ti /= p.norm;
    return p;
}

std::vector<Patch> LandPipeline::extract_patches(const HeightMap &map, int R,
                                                 int step) {
    Order orders = disc_order(R);
    std::vector<Patch> patches;
    patches.reserve((map.width / step + 1) * (map.height / step + 1));

    for (int cy = 0; cy < map.height; cy += step)
        for (int cx = 0; cx < map.width; cx += step)
            patches.push_back(extract(map, cx, cy, orders));
}

std::vector<SparsePrimitive>
LandPipeline::decompose(const std::vector<Patch> &patches,
                        const Eigen::MatrixXd &D,
                        int s) { // s = targeted sparsity

    std::vector<SparsePrimitive> prims(patches.size());

    for (int i = 0; i < patches.size(); i++) {
        const Patch &P = patches[i];
        SparsePrimitive &S = prims[i];

        S.cx = P.cx;
        S.cy = P.cy;
        S.zi = P.zi;

        if (P.norm < 1e-9) // flat patch f_i = z_i
            continue;

        Eigen::VectorXd a;
        OMP local;
        local.compute_OMP(P.Ti, D, s, a);
        for (int j = 0; j < a.size(); j++)
            if (a(j) != 0.0)
                S.coef.push_back({j, a(j) * P.norm});
    }

    return prims;
}

HeightMap LandPipeline::reconstruct(const std::vector<SparsePrimitive> &prims,
                                    const Eigen::MatrixXd &D, int R, int scale,
                                    int width, int height) const {}

void LandPipeline::learning_dic(int R, const HeightMap &map) {
    radius = R;
    step = R;
    high_res_map = &map;
    extract_patches(map, high_res_patches);
}