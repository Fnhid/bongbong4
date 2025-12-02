#pragma once
#include <glad/glad.h>
#include "Vec3.h"

class Sphere {
public:
    Sphere(float radius = 0.3f);

    void setPosition(float x, float y, float z);
    void setPosition(const Vec3& p);
    Vec3 getPosition() const;

    void draw() const;

private:
    Vec3  m_pos;
    float m_radius;
};
