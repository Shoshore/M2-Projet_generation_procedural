#ifndef LIGHT
#define LIGHT

#include <Eigen>

class Light {
  private:
    Eigen::Vector3f lightPos;
    Eigen::Vector3f lightColor;

  public:
    Light() : lightPos(0.0f, 0.0f, 0.0f), lightColor(1.0f, 1.0f, 1.0f) {}

    Light(const Eigen::Vector3f &pos, const Eigen::Vector3f &color)
        : lightPos(pos), lightColor(color) {}

    Eigen::Vector3f getLightPos() const { return lightPos; }

    void setLightPos(const Eigen::Vector3f &pos) { lightPos = pos; }

    Eigen::Vector3f getLightColor() const { return lightColor; }

    void setLightColor(const Eigen::Vector3f &color) { lightColor = color; }
};

#endif