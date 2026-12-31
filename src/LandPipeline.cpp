#include "LandPipeline.h"
#include "src/Utils.h"

#include <algorithm>
#include <iostream>
#include <iterator>
#include <limits>
#include <numeric>
#include <random>

LandPipeline::LandPipeline() : omp(OMP()) {}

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

double LandPipeline::upsample(const HeightMap &m, int x, int y, int f) {
    const double u = std::clamp((x + 0.5) / f - 0.5, 0.0, m.width - 1.0);
    const double v = std::clamp((y + 0.5) / f - 0.5, 0.0, m.height - 1.0);
    const int x0 = int(u), y0 = int(v);
    const int x1 = std::min(x0 + 1, m.width - 1),
              y1 = std::min(y0 + 1, m.height - 1);
    const double a = u - x0, b = v - y0;
    return (1 - b) * ((1 - a) * m.at(x0, y0) + a * m.at(x1, y0)) +
           b * ((1 - a) * m.at(x0, y1) + a * m.at(x1, y1));
}

HeightMap LandPipeline::amplification_reconstruction(
    const HeightMap &low_res_map, const std::vector<SparsePrimitive> &sparses,
    const Eigen::MatrixXd &D_high, int R, int f, const std::string &path) {
    const int W = low_res_map.width * f, H = low_res_map.height * f;
    Eigen::MatrixXd acc = Eigen::MatrixXd::Zero(H, W);
    Eigen::MatrixXd weight = Eigen::MatrixXd::Zero(H, W);
    const Order orders = disc_order(R);

    for (const SparsePrimitive &q : sparses) {
        Eigen::VectorXd h = Eigen::VectorXd::Constant(D_high.rows(), q.zi);
        for (const auto &[atom, value] : q.coef)
            h += value * D_high.col(atom);

        int row = 0;
        for (const auto &[dx, dy] : orders) {
            for (int j = 0; j < f; j++)
                for (int i = 0; i < f; i++, row++) {
                    const int x = (q.cx + dx) * f + i;
                    const int y = (q.cy + dy) * f + j;
                    if (x < 0 || y < 0 || x >= W || y >= H)
                        continue;

                    const double d = std::hypot(dx + (i + 0.5) / f - 0.5,
                                                dy + (j + 0.5) / f - 0.5);
                    const double r = d / R;
                    if (r >= 1.0)
                        continue;
                    const double w = 1.0 - r * r;

                    acc(y, x) += w * h(row);
                    weight(y, x) += w;
                }
        }
    }

    HeightMap res(W, H);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++)
            res(x, y) = weight(y, x) > 0
                            ? float(acc(y, x) / weight(y, x))
                            : float(upsample(low_res_map, x, y, f));
    return res;
}

HeightMap LandPipeline::amplification(const HeightMap &low_res_map,
                                      const HeightMap &high_res_map, int R,
                                      int nb_atom, int step, int s,
                                      int max_iter, unsigned seed, int f) {
    // multi res operation
    HeightMap multi_res_map = downsample(high_res_map, f);

    Eigen::MatrixXd F;
    Eigen::MatrixXd candidates;
    std::vector<int> kept;

    std::vector<Patch> multi_res_patches =
        extract_patches(multi_res_map, R, step);
    patches_to_matrices(multi_res_patches, F, candidates, kept);

    std::vector<int> idx =
        learn_dictionary(F, candidates, nb_atom, s, max_iter, seed);
    Eigen::MatrixXd D;
    idxToMatrix(D, candidates, idx);
    // high corres
    const Order orders = disc_order(R);
    Eigen::MatrixXd D_high(orders.size() * f * f, idx.size());

    for (size_t a = 0; a < idx.size(); a++) {
        const Patch &p = multi_res_patches[kept[idx[a]]];
        const double norm = p.norm > 1e-12 ? p.norm : 1.0;
        int row = 0;

        for (const auto &[dx, dy] : orders) {
            const int lx = std::clamp(p.cx + dx, 0, multi_res_map.width - 1);
            const int ly = std::clamp(p.cy + dy, 0, multi_res_map.height - 1);

            for (int j = 0; j < f; ++j)
                for (int i = 0; i < f; ++i) {
                    const int x = lx * f + i, y = ly * f + j;
                    D_high(row++, a) = (high_res_map.at(x, y) - p.zi) / norm;
                }
        }
    }
    // low res opreations
    low_res_patches = extract_patches(low_res_map, R, step);
    std::vector<SparsePrimitive> sparses = decompose(low_res_patches, D, s);
    // reconstruction
    HeightMap amplified;
    return amplification_reconstruction(low_res_map, sparses, D_high, R, f,
                                        "./assets/result/amplified.png");
}

std::vector<NoiseAtom> LandPipeline::make_noise_atoms(NoiseType type, int M,
                                                      int R,
                                                      unsigned seed) const {

    std::mt19937 rng(seed);
    std::uniform_real_distribution<double> unit(0.0, 1.0);
    const Order orders = disc_order(R);

    std::vector<NoiseAtom> atoms;

    while (atoms.size() < M) {
        NoiseAtom a;
        a.type = type;

        double lambda = R * (1.0 + 3.0 * unit(rng));
        double gain = 1.0;

        for (int j = 0; j < NB_TERMES; j++) {
            a.lambda[j] = lambda;
            a.a[j] = gain * unit(rng);

            lambda /= 2.0;
            gain /= 2.0;
        }

        a.decal_x = 1000.0 * unit(rng);
        a.decal_y = 1000.0 * unit(rng);

        // TODO moyenne et norme sur le disque, calclulées une fois pour toutes
    }
    return atoms;
}
