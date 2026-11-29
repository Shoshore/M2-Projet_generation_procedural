#ifndef LAND_PIPELINE_H
#define LAND_PIPELINE_H

#include "Utils.h"
#include "OMP.h"
#include <lib/stb_image.h>


class LandPipeline {
    public:
        LandPipeline(const std::string& hight_res_filename, const std::string& low_res_filename);

        void generate_land(int R = 30, int nb_atom = 8);
        void learning_dic(int R = 100);
    private:
        void extract_patches(HeightMap& map, std::vector<Patch>& patches);
        Patch extract(int cx, int cy, size_t nb_pixels, HeightMap& map);
        OMP omp;
        HeightMap hight_res_map;
        HeightMap low_res_map;
        std::vector<Patch> low_res_patches;
        std::vector<Patch> hight_res_patches;
        int radius;
        int step;
        int s;
};

#endif
