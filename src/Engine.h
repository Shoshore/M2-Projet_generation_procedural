#ifndef ENGINE
#define ENGINE

#include "Controls.h"
#include "Mesh.h"
#include "Viewport.h"
#include "src/Utils.h"
#include "SceneObject.h" 

class Engine {
  public:
    Engine();
    void loadMesh(const char *path);
    void run();
    void runShader();
    void loadHeightMap(const char *path);
    void loadHeightMap(const HeightMap &map);
    void ShaderloadHeightMap(const HeightMap &map);

  private:
    void initLight();
    void initGL();
    void render();
    void renderShader();

    Viewport m_viewport;
    Controls m_controls{m_viewport};
    Mesh m_mesh;
    std::unique_ptr<SceneObject> m_terrain;
    std::vector<Light> m_lights;
};

#endif