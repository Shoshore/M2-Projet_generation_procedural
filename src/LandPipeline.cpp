#include "LandPipeline.h"
#include "src/Utils.h"

#include <algorithm>
#include <iostream>
#include <iterator>
#include <limits>
#include <numeric>
#include <random>

LandPipeline::LandPipeline() : omp(OMP()) {}

// TODO : put somehow dict input
// std::vector<uint> LandPipeline::generate_land(int R, int nb_atom,
//                                               const HeightMap &map) {
//     radius = R;
//     step = radius;
//     s = nb_atom;

//     // extract_patches(map, low_res_patches);

//     std::vector<Eigen::VectorXd> vec_coeff;
//     size_t lr_size = low_res_patches.size();
//     for (size_t p = 0; p < lr_size; p++) {
//         Eigen::VectorXd coeff;
//         // omp.compute_OMP(low_res_patches[p], HERE DICT, nb_atom, coeff);
//         vec_coeff.push_back(coeff);
//     }
//     std::vector<uint> new_heighmap;
//     // TODO : with the 1:1 dict multi res give back the new heighmap
//     return new_heighmap;
// }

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
    return patches;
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

// void LandPipeline::learning_dic(int R, const HeightMap &map) {
//     radius = R;
//     step = R;
//     high_res_map = &map;
//     extract_patches(map, high_res_patches);
// }

void LandPipeline::patches_to_matrices(const std::vector<Patch> &patches,
                                       Eigen::MatrixXd &F,
                                       Eigen::MatrixXd &candidates,
                                       std::vector<int> &kept) {
    kept.clear();
    for (size_t i = 0; i < patches.size(); i++)
        if (patches[i].norm > 1e-3)
            kept.push_back(i);

    const int K = patches[0].Ti.size();
    const int n = kept.size();

    F.resize(K, n);
    candidates.resize(K, n);

    for (int c = 0; c < n; c++) {
        const Patch &P = patches[kept[c]];
        candidates.col(c) = P.Ti;
        F.col(c) = P.Ti * P.norm;
    }
}

std::vector<int>
LandPipeline::learn_dictionary(const Eigen::MatrixXd &F,
                               const Eigen::MatrixXd &candidates, int N, int s,
                               int max_iter, unsigned seed) {
    const int K = candidates.rows();
    const int n = candidates.cols();
    N = std::min(N, n);

    // 1. dictionnaire initial : N patches tirés au hasard, sans doublon
    std::vector<int> all(n);
    std::iota(all.begin(), all.end(), 0); // 0, 1, ..., n-1
    std::vector<int> idx;
    std::sample(all.begin(), all.end(), std::back_inserter(idx), N,
                std::mt19937(seed));

    double prev_err = std::numeric_limits<double>::max();
    for (int it = 0; it < max_iter; it++) {
        Eigen::MatrixXd D(K, N);
        for (int j = 0; j < N; j++)
            D.col(j) = candidates.col(idx[j]);

        // 2. codage parcimonieux de TOUS les patches sur D (étape 1 du K-SVD)
        Eigen::MatrixXd X = Eigen::MatrixXd::Zero(N, n);
        for (int i = 0; i < n; i++) {
            Eigen::VectorXd coeff;
            omp.compute_OMP(F.col(i), D, s, coeff);
            X.col(i) = coeff;
        }

        Eigen::MatrixXd Res = F - D * X; // résidu de chaque patch
        double err = Res.squaredNorm();  // ||F - D X||_F^2 (équation 2)
        std::cout << "iter " << it << "  erreur = " << err << std::endl;
        if (prev_err - err < 1e-3 * prev_err)
            break; // convergence
        prev_err = err;

        // 3. mise à jour des atomes, un par un (étape 2 du K-SVD)
        for (int j = 0; j < N; j++) {
            std::vector<int> users; // patches qui utilisent l'atome j
            for (int i = 0; i < n; i++)
                if (X(j, i) != 0.0)
                    users.push_back(i);
            if (users.empty())
                continue;

            // erreur restreinte : résidu + contribution de l'atome j
            Eigen::MatrixXd E(K, users.size());
            for (size_t u = 0; u < users.size(); u++)
                E.col(u) = Res.col(users[u]) + D.col(j) * X(j, users[u]);

            // score de chaque candidat c : sum_u <E_u, d_c>^2
            Eigen::MatrixXd S = candidates.transpose() * E; // n x |users|
            Eigen::VectorXd score = S.array().square().rowwise().sum();
            for (int k = 0; k < N; k++)
                if (k != j)
                    score(idx[k]) = -1.0; // pas de doublon dans le dictionnaire

            int best;
            score.maxCoeff(&best);

            // remplacement + coefficients optimaux + résidu mis à jour
            idx[j] = best;
            D.col(j) = candidates.col(best);
            for (size_t u = 0; u < users.size(); u++) {
                X(j, users[u]) = S(best, u);
                Res.col(users[u]) = E.col(u) - D.col(j) * X(j, users[u]);
            }
        }
    }
    return idx;
}