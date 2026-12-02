#ifndef LAND_PIPELINE_H
#define LAND_PIPELINE_H

#include "Utils.h"
#include "OMP.h"
#include <lib/stb_image.h>


class LandPipeline {
    public:
        LandPipeline();

        std::vector<uint> generate_land(int R, int nb_atom, const HeightMap& map);
        void learning_dic(int R, const HeightMap& map);
    private:
        void extract_patches(const HeightMap& map, std::vector<Patch>& patches);
        Patch extract(int cx, int cy, size_t nb_pixels, const HeightMap& map);
        OMP omp;
        std::vector<Patch> low_res_patches;
        std::vector<Patch> hight_res_patches;
        HeightMap hight_res_map;
        int radius;
        int step;
        int s;
};

#endif
