#include "Sphere.h"
#include <cmath>

Sphere::Sphere(float radius)
    : m_pos(0.0f, 0.0f, 0.0f)
    , m_radius(radius)
{
}

void Sphere::setPosition(float x, float y, float z)
{
    m_pos.x = x;
    m_pos.y = y;
    m_pos.z = z;
}

void Sphere::setPosition(const Vec3& p)
{
    m_pos = p;
}

Vec3 Sphere::getPosition() const
{
    return m_pos;
}

void Sphere::draw() const
{
    glPushMatrix();
    glTranslatef(m_pos.x, m_pos.y, m_pos.z);

    glColor3f(0.2f, 0.4f, 1.0f);   // 플레이어 색

    constexpr float PI = 3.14159265358979323846f; 

    const int slices = 24;   // 경도 분할
    const int stacks = 24;   // 위도 분할

    for (int i = 0; i < stacks; ++i)
    {
        float phi1 = PI * (-0.5f + static_cast<float>(i)       / stacks);
        float phi2 = PI * (-0.5f + static_cast<float>(i + 1)   / stacks);

        float y1 = m_radius * std::sinf(phi1);
        float y2 = m_radius * std::sinf(phi2);

        float r1 = m_radius * std::cosf(phi1);
        float r2 = m_radius * std::cosf(phi2);

        glBegin(GL_TRIANGLE_STRIP);
        for (int j = 0; j <= slices; ++j)
        {
            float theta = 2.0f * PI * static_cast<float>(j) / slices;
            float ct = std::cosf(theta);
            float st = std::sinf(theta);

            // 위쪽 링
            float x1 = r1 * ct;
            float z1 = r1 * st;
            glNormal3f(x1 / m_radius, y1 / m_radius, z1 / m_radius);
            glVertex3f(x1, y1, z1);

            // 아래쪽 링
            float x2 = r2 * ct;
            float z2 = r2 * st;
            glNormal3f(x2 / m_radius, y2 / m_radius, z2 / m_radius);
            glVertex3f(x2, y2, z2);
        }
        glEnd();
    }

    glPopMatrix();
}
