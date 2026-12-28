#include "src/Engine.h"
#include "src/LandPipeline.h"
#include "src/Utils.h"

void process(Engine &engine) {
    LandPipeline land = LandPipeline();
    HeightMap high_res_map("assets/heightmap/iceland_heightmap.png");
    HeightMap low_res_map("assets/heightmap/everest.png");
    HeightMap amplified;
    amplified = land.amplification(low_res_map, high_res_map, 16, 512, 16, 3, 20, 20, 4);
    engine.loadHeightMap(amplified);
}


int main(int argc, char **argv) {
    Engine engine;
    process(engine);
    engine.run();
}
