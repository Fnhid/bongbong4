#include "Sphere.h"

Sphere::Sphere()
    : m_x(0), m_y(0), m_z(0)
    , m_r(1), m_g(0), m_b(0)
    , m_radius(0.5f)
{
}

void Sphere::setPosition(float x, float y, float z) {
    m_x = x;
    m_y = y;
    m_z = z;
}

void Sphere::setColor(float r, float g, float b) {
    m_r = r;
    m_g = g;
    m_b = b;
}

void Sphere::setRadius(float radius) {
    m_radius = radius;
}

void Sphere::draw() const {
    glPushMatrix();
    glTranslatef(m_x, m_y, m_z);
    glColor3f(m_r, m_g, m_b);

    const int slices = 16;
    const int stacks = 16;

    for (int i = 0; i < stacks; ++i) {
        float lat0 = M_PI * (-0.5f + (float)i / stacks);
        float z0 = m_radius * std::sin(lat0);
        float zr0 = m_radius * std::cos(lat0);

        float lat1 = M_PI * (-0.5f + (float)(i + 1) / stacks);
        float z1 = m_radius * std::sin(lat1);
        float zr1 = m_radius * std::cos(lat1);

        glBegin(GL_QUAD_STRIP);
        for (int j = 0; j <= slices; ++j) {
            float lng = 2 * M_PI * (float)j / slices;
            float x = std::cos(lng);
            float y = std::sin(lng);

            glVertex3f(x * zr0, y * zr0, z0);
            glVertex3f(x * zr1, y * zr1, z1);
        }
        glEnd();
    }

    glPopMatrix();
}
