#include "src/Engine.h"
#include <iostream>
#include "src/LandPipeline.h"

int main(int argc, char **argv) {
    Engine engine;
    // engine.loadHeightMap("assets/heightmap/everest.png");
    // engine.run();
    LandPipeline land = LandPipeline();
    // land.generate_land(30, 8, "assets/heightmap/everest.png");
    // land.learning_dic(100, "assets/heightmap/everest.png");

    std::cout << "Done" << std::endl;
}