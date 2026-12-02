#ifndef UTILS_H
#define UTILS_H

#include <algorithm>
#include <string>
#include <Eigen>
#include <lib/stb_image.h>


struct HeightMap {
    int width = 0, height = 0, nChannels = 0;
    unsigned char *image = nullptr;

    HeightMap(const std::string &filename) {
        image = stbi_load(filename.c_str(), &width, &height, &nChannels, 0);
    }
    HeightMap() {}

    ~HeightMap() {
        if (image)
            stbi_image_free(image);
    }

    void load_map(const std::string &filename) {
        if (image)
            stbi_image_free(image);
        image = stbi_load(filename.c_str(), &width, &height, &nChannels, 0);
    }
    float at(int x, int y) const {
        x = std::clamp(x, 0, width - 1);
        y = std::clamp(y, 0, height - 1);
        return image[(y * width + x) * nChannels];
    }
};

struct Patch {
    int cx, cy;
    double norm;
    Eigen::VectorXd Ti;
};

#endif
