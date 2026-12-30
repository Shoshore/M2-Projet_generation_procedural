#ifndef UTILS_H
#define UTILS_H

#include <Eigen>
#include <algorithm>
#include <lib/stb_image.h>
#include <random>
#include <string>

struct HeightMap {
    int width = 0, height = 0;
    std::vector<float> data;

    HeightMap() {}
    HeightMap(int w, int h, float v = 0.f)
        : width(w), height(h), data(w * h, v) {}
    explicit HeightMap(const std::string &filename) { load_map(filename); }

    void load_map(const std::string &filename) {
        int n = 0;
        unsigned short *img =
            stbi_load_16(filename.c_str(), &width, &height, &n, 0);

        if (!img) {
            width = height = 0;
            data.clear();
            return;
        }

        data.resize(width * height);
        for (size_t i = 0; i < data.size(); i++)
            data[i] = img[i * n] / 257.f;
        stbi_image_free(img);
    }

    float &operator()(int x, int y) { return data[y * width + x]; }
    float operator()(int x, int y) const { return data[y * width + x]; }

    float at(int x, int y) const {
        x = std::clamp(x, 0, width - 1);
        y = std::clamp(y, 0, height - 1);
        return data[y * width + x];
    }
};

inline HeightMap downsample(const HeightMap &map, int f) {
    HeightMap res(map.width / f, map.height / f);

    for (int y = 0; y < res.height; y++)
        for (int x = 0; x < res.width; x++) {
            double sample = 0;

            for (int j = 0; j < f; j++)
                for (int i = 0; i < f; i++)
                    sample += map.at(x * f + i, y * f + j);
            res(x, y) = float(sample / (f * f)); // mean
        }

    return res;
}

// TODO : a PSNR function

// TODO : save a pgm????

// To get the order of the pixels in a given disc (ORDRE DES COMPOSANTES)
using Order = std::vector<std::pair<int, int>>;
inline Order disc_order(int R) {
    Order order;
    for (int dy = -R; dy <= R; dy++)
        for (int dx = -R; dx <= R; dx++)
            if (dx * dx + dy * dy <= R * R)
                order.push_back({dx, dy});
    return order;
}

// 4.2
struct Patch {
    int cx, cy;
    double zi;
    double norm;
    Eigen::VectorXd Ti;
};

// 4.1 c_i, z_i et X_i stocké sous forme creuse (j, x_j).
struct SparsePrimitive {
    int cx = 0, cy;
    double zi = 0;
    std::vector<std::pair<int, double>> coef;
};

inline const std::vector<int> &permutation() {
    static const std::vector<int> table = [] {
        std::vector<int> p(256);
        std::iota(p.begin(), p.end(), 0);
        std::shuffle(p.begin(), p.end(), std::mt19937(0));
        return p;
    }();

    return table;
}

inline double gradient_dot(int ix, int iy, double dx, double dy) {
    static const double gradient[8][2] = {{1, 1}, {-1, 1}, {1, -1}, {-1, -1},
                                          {1, 0}, {-1, 0}, {0, 1},  {0, -1}};

    const std::vector<int> &perm = permutation();
    const int h = perm[(perm[ix & 255] + iy) & 255] % 8;
    return gradient[h][0] * dx + gradient[h][1] * dy;
}

inline double perlin(double x, double y) {
    const int ix = int(std::floor(x)), iy = int(std::floor(y));
    const double fx = x - ix, fy = y - iy;

    // courbe de lissage de Perlin : 6t^5 - 15t^4 + 10t^3
}

enum class NoiseType {
    Perlin,
    Ridged,
    RidgedMulti
}; // c'est les seuls types de bruits que j'ai trouvé dans le papier

// dans la figure 4 il y a 8 termes donc je dois les avoir quelque part
const int NB_TERMES = 8;

inline void idxToMatrix(Eigen::MatrixXd &D, Eigen::MatrixXd &candidates,
                        std::vector<int> idx) {
    D.resize(0, 0); // clear matrix
    D.resize(candidates.rows(), idx.size());
    for (size_t j = 0; j < idx.size(); j++)
        D.col(j) = candidates.col(idx[j]); // atome j = patch numéro idx[j]
}

#endif
