#include "Board.h"

Board::Board()
    : m_tileSize(1.0f)
{
}

void Board::setCells(const std::vector<std::vector<MazeCell>>& cells,
                     float tileSize)
{
    m_cells    = cells;
    m_tileSize = tileSize;
}

void Board::drawCell(int row, int col, const MazeCell& cell) const
{
    float x = col * m_tileSize;
    float z = row * m_tileSize;
    float y = 0.0f;

    float w = m_tileSize;
    float h = 1.0f;       // 벽 높이
    float t = 0.05f * w;  // 벽 두께

    // 바닥
    glColor3f(0.2f, 0.2f, 0.2f);
    glBegin(GL_QUADS);
    glVertex3f(x,      y,      z);
    glVertex3f(x + w,  y,      z);
    glVertex3f(x + w,  y,      z + w);
    glVertex3f(x,      y,      z + w);
    glEnd();

    glColor3f(0.6f, 0.6f, 0.6f);

    // 위쪽 벽 (z 방향)
    if (cell.wallUp) {
        glBegin(GL_QUADS);
        glVertex3f(x,      y,        z);
        glVertex3f(x + w,  y,        z);
        glVertex3f(x + w,  y + h,    z);
        glVertex3f(x,      y + h,    z);
        glEnd();
    }

    // 아래쪽 벽
    if (cell.wallDown) {
        float zz = z + w;
        glBegin(GL_QUADS);
        glVertex3f(x,      y,        zz);
        glVertex3f(x + w,  y,        zz);
        glVertex3f(x + w,  y + h,    zz);
        glVertex3f(x,      y + h,    zz);
        glEnd();
    }

    // 왼쪽 벽
    if (cell.wallLeft) {
        glBegin(GL_QUADS);
        glVertex3f(x,      y,      z);
        glVertex3f(x,      y,      z + w);
        glVertex3f(x,      y + h,  z + w);
        glVertex3f(x,      y + h,  z);
        glEnd();
    }

    // 오른쪽 벽
    if (cell.wallRight) {
        float xx = x + w;
        glBegin(GL_QUADS);
        glVertex3f(xx,     y,      z);
        glVertex3f(xx,     y,      z + w);
        glVertex3f(xx,     y + h,  z + w);
        glVertex3f(xx,     y + h,  z);
        glEnd();
    }

    // 아이템 / goal 표시
    if (cell.type == 2 || cell.type == 4 || cell.type == 3) {
        float m = w * 0.25f;
        float yy = y + 0.02f;

        if (cell.type == 2)      glColor3f(1.0f, 1.0f, 0.0f);  // speed
        else if (cell.type == 4) glColor3f(0.0f, 0.7f, 1.0f);  // vision
        else if (cell.type == 3) glColor3f(1.0f, 0.0f, 0.0f);  // goal

        glBegin(GL_QUADS);
        glVertex3f(x + m,     yy, z + m);
        glVertex3f(x + w - m, yy, z + m);
        glVertex3f(x + w - m, yy, z + w - m);
        glVertex3f(x + m,     yy, z + w - m);
        glEnd();
    }
}

void Board::draw() const
{
    if (m_cells.empty()) return;

    int rows = static_cast<int>(m_cells.size());
    int cols = static_cast<int>(m_cells[0].size());

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            drawCell(r, c, m_cells[r][c]);
        }
    }
}
