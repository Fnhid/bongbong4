#pragma once
#include <glad/glad.h>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

class Sphere {
public:
    Sphere();

    void setPosition(float x, float y, float z);
    void setColor(float r, float g, float b);
    void setRadius(float radius);

    void draw() const;

private:
    float m_x, m_y, m_z;
    float m_r, m_g, m_b;
    float m_radius;
};
