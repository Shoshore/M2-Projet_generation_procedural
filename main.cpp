#include "src/Engine.h"
#include <iostream>
#include "src/LandPipeline.h"

int main(int argc, char **argv) {
    Engine engine;
    // engine.loadHeightMap("assets/heightmap/everest.png");
    engine.run();
    LandPipeline land = LandPipeline("assets/heightmap/everest.png","assets/heightmap/mtp.png" );
    land.generate_land(30, 8);


    std::cout << "Done" << std::endl;
}