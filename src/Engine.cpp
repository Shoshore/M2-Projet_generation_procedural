#include "Engine.h"
#include "src/Texture.h"

Engine::Engine() { initGL(); }

void Engine::run() {
    while (!m_viewport.shouldClose()) {
        m_viewport.pollEvents();
        m_controls.update();
        render();
        m_viewport.swapBuffers();
    }
}

void Engine::runShader() {
    while (!m_viewport.shouldClose()) {
        m_viewport.pollEvents();
        m_controls.update();
        renderShader();
        m_viewport.swapBuffers();
    }   
}

void Engine::initGL() {
    initLight();
    glCullFace(GL_BACK);
    glEnable(GL_CULL_FACE);
    glDepthFunc(GL_LESS);
    glEnable(GL_DEPTH_TEST);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_COLOR_MATERIAL);
    glClearColor(0.9f, 0.9f, 0.9f, 1.0f);
}

void Engine::initLight() {
    GLfloat light_position1[4] = {22.0f, 16.0f, 50.0f, 0.0f};
    GLfloat direction1[3] = {-52.0f, -16.0f, -50.0f};
    GLfloat color1[4] = {1, 1, 1, 1};
    GLfloat ambient[4] = {1, 1, 1, 1};

    glLightfv(GL_LIGHT1, GL_POSITION, light_position1);
    glLightfv(GL_LIGHT1, GL_SPOT_DIRECTION, direction1);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, color1);
    glLightfv(GL_LIGHT1, GL_SPECULAR, color1);
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ambient);
    glEnable(GL_LIGHT1);
    glEnable(GL_LIGHTING);
}

void Engine::loadMesh(const char *path) { m_mesh.loadOFF(path); }

void Engine::loadHeightMap(const char *path) { m_mesh.loadHeightMap(path); }
void Engine::loadHeightMap(const HeightMap &map) { m_mesh.loadHeightMap(map); }

void Engine::ShaderloadHeightMap(const HeightMap &map) {
    m_mesh.ShaderloadHeightMap(map);

    m_terrain = std::make_unique<SceneObject>(
        "shaders/Cook_torrence_vs.glsl",
        "shaders/Cook_torrence_fs.glsl",
        m_mesh);

    m_terrain->addAlbedoMap(Texture("assets/PavingStones/PavingStones_Color.png"));
    m_terrain->addNormalMap(Texture("assets/PavingStones/PavingStones_NormalGL.png"));
    m_terrain->addRoughnessMap(Texture("assets/PavingStones/PavingStones_Roughness.png"));
    m_terrain->addAoMap(Texture("assets/PavingStones/PavingStones_AmbientOcclusion.png"));
    m_terrain->setMetallic(0.0f);

    const float size = static_cast<float>(std::max(map.width, map.height));
    const Eigen::Vector3f pos(0.0f, size, 0.5f * size);
    const float intensity = 3.0f * pos.squaredNorm(); // compense l'atténuation 1/d²

    m_lights.clear();
    m_lights.emplace_back(pos, Eigen::Vector3f::Constant(intensity));
}

void Engine::render() {
    glViewport(0, 0, m_viewport.width(), m_viewport.height());
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    const Camera &cam = m_controls.camera();

    glMatrixMode(GL_PROJECTION);
    glLoadMatrixf(cam.projectionMatrix().data());

    glMatrixMode(GL_MODELVIEW);
    glLoadMatrixf(cam.viewMatrix().data());

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glDisable(GL_BLEND);
    glColor3f(0.4f, 0.4f, 0.8f);

    glPolygonMode(GL_FRONT_AND_BACK,
                  m_controls.wireframe() ? GL_LINE : GL_FILL);
    m_mesh.draw();
}

void Engine::renderShader() {
    glViewport(0, 0, m_viewport.width(), m_viewport.height());
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glEnable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glPolygonMode(GL_FRONT_AND_BACK,
                  m_controls.wireframe() ? GL_LINE : GL_FILL);

    if (m_terrain)
        m_terrain->draw(m_controls.camera(), m_lights);
}