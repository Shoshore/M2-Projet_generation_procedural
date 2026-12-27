
#ifndef TRANSFORM
#define TRANSFORM

#include <Eigen/Dense>
#include <cmath>
#include <iostream>

class Transform {
    Eigen::Matrix4f m_matrix;

    inline static Eigen::Matrix4f buildMat4(const Eigen::Matrix3f &mat) {
        Eigen::Matrix4f result = Eigen::Matrix4f::Identity();

        for (size_t i = 0; i < 3; i++) {
            for (size_t j = 0; j < 3; j++) {
                result(i, j) = mat(i, j);
            }
        }

        return result;
    }

  public:
    Transform() : m_matrix(Eigen::Matrix4f::Identity()) {}

    inline Eigen::Matrix4f getMatrix() const {
        return this->m_matrix;
    }

    inline Transform &scale(float x, float y, float z) {
        Eigen::Matrix4f s = Eigen::Matrix4f::Identity();

        s(0, 0) = x;
        s(1, 1) = y;
        s(2, 2) = z;

        this->m_matrix *= s;
        return *this;
    }

    inline Transform &scale(float value) {
        return this->scale(value, value, value);
    }

    inline Transform &scale(const Eigen::Vector3f &s) {
        return this->scale(s(0), s(1), s(2));
    }

    inline Transform &skew(const Eigen::Matrix3f &skewMatrix) {
        this->m_matrix *= buildMat4(skewMatrix);
        return *this;
    }

    inline Transform &translate(float x, float y, float z) {
        Eigen::Matrix4f t = Eigen::Matrix4f::Identity();

        t(3, 0) = x;
        t(3, 1) = y;
        t(3, 2) = z;

        this->m_matrix *= t;
        return *this;
    }

    inline Transform &translate(float value) {
        return this->translate(value, value, value);
    }

    inline Transform &translate(const Eigen::Vector3f &s) {
        return this->translate(s(0), s(1), s(2));
    }

    inline Transform &rotationX(float angle) {
        const float rad = angle * static_cast<float>(M_PI) / 180.f;
        const float c = std::cos(rad);
        const float s = std::sin(rad);

        Eigen::Matrix3f r;
        r << 1.f, 0.f, 0.f,
             0.f, c,   s,
             0.f, -s,  c;

        this->m_matrix *= buildMat4(r);
        return *this;
    }

    inline Transform &rotationY(float angle) {
        const float rad = angle * static_cast<float>(M_PI) / 180.f;
        const float c = std::cos(rad);
        const float s = std::sin(rad);

        Eigen::Matrix3f r;
        r << c,   0.f, -s,
             0.f, 1.f, 0.f,
             s,   0.f, c;

        this->m_matrix *= buildMat4(r);
        return *this;
    }

    inline Transform &rotationZ(float angle) {
        const float rad = angle * static_cast<float>(M_PI) / 180.f;
        const float c = std::cos(rad);
        const float s = std::sin(rad);

        Eigen::Matrix3f r;
        r << c,   s,   0.f,
             -s,  c,   0.f,
             0.f, 0.f, 1.f;

        this->m_matrix *= buildMat4(r);
        return *this;
    }

    inline Transform &transform(const Transform &transform) {
        this->m_matrix *= transform.m_matrix;
        return *this;
    }

    inline Eigen::Vector4f computeVec4(const Eigen::Vector4f &in) const {
        return this->m_matrix * in;
    }

    inline Eigen::Vector3f computeVec3(const Eigen::Vector3f &in) const {
        Eigen::Vector4f tmp(in(0), in(1), in(2), 1.f);
        tmp = this->m_matrix * tmp;

        return Eigen::Vector3f(tmp(0), tmp(1), tmp(2));
    }

    inline Eigen::Matrix4f computeMat4(const Eigen::Matrix4f &in) const {
        return this->m_matrix * in;
    }

    inline Eigen::Vector3f getPosition() const {
        return {
            this->m_matrix(3, 0),
            this->m_matrix(3, 1),
            this->m_matrix(3, 2)
        };
    }

    inline void print() const {
        std::cout << this->m_matrix << "\n";
    }
};

inline Transform scale(float x, float y, float z) {
    Transform t;
    return t.scale(x, y, z);
}

inline Transform scale(float value) {
    Transform t;
    return t.scale(value);
}

inline Transform scale(const Eigen::Vector3f &s) {
    Transform t;
    return t.scale(s);
}

inline Transform skew(const Eigen::Matrix3f &skewMatrix) {
    Transform t;
    return t.skew(skewMatrix);
}

inline Transform translate(float x, float y, float z) {
    Transform t;
    return t.translate(x, y, z);
}

inline Transform translate(float value) {
    Transform t;
    return t.translate(value);
}

inline Transform translate(const Eigen::Vector3f &s) {
    Transform t;
    return t.translate(s);
}

inline Transform rotationX(float angle) {
    Transform t;
    return t.rotationX(angle);
}

inline Transform rotationY(float angle) {
    Transform t;
    return t.rotationY(angle);
}

inline Transform rotationZ(float angle) {
    Transform t;
    return t.rotationZ(angle);
}

#endif // TRANSFORM
