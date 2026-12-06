#include "src/Engine.h"
#include "src/LandPipeline.h"
#include <iostream>
#include <set>

int main(int argc, char **argv) {
    // Engine engine;
    // engine.loadHeightMap("assets/heightmap/everest.png");
    // engine.run();
    // LandPipeline land = LandPipeline();
    // land.generate_land(30, 8, "assets/heightmap/everest.png");
    // land.learning_dic(100, "assets/heightmap/everest.png");
    // std::cout << "Done" << std::endl;

    HeightMap map("assets/heightmap/everest.png");
    LandPipeline land;

    auto patches = land.extract_patches(map, 16, 8);
    Eigen::MatrixXd F, candidates;
    std::vector<int> kept;
    LandPipeline::patches_to_matrices(patches, F, candidates, kept);

    int N = 64;
    std::vector<int> idx = land.learn_dictionary(F, candidates, N, 2, 10, 67);

    std::set<int> distinct(idx.begin(), idx.end());
    std::cout << "atomes : " << idx.size() << " (attendu " << N << ")\n";
    std::cout << "distincts : " << distinct.size() << " (attendu " << N
              << ")\n";
}