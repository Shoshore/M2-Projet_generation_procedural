#include "src/Engine.h"
#include "src/LandPipeline.h"
#include "src/Utils.h"
#include <iostream>

int main(int argc, char **argv) {
    LandPipeline land = LandPipeline();
    HeightMap map("assets/heightmap/iceland_heightmap.png");
    HeightMap map2("assets/heightmap/everest.png");
    HeightMap map3;
    map3 = land.amplification(map2, map, 16, 512, 16, 3, 20, 20, 4);
    Engine engine;
    engine.loadHeightMap(map3);
    engine.run();
}
