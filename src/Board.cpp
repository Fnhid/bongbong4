#include "Board.h"
#include <glad/glad.h>

Board::Board() : m_tileSize(1.0f) {}

void Board::setCells(const std::vector<std::vector<MazeCell>>& cells, float tileSize) {
    m_cells = cells;
    m_tileSize = tileSize;
}

void Board::drawCube(float x, float y, float z, float w, float h, float d) const {
  glBegin(GL_QUADS);

  // Front
  glVertex3f(x, y, z + d);
  glVertex3f(x + w, y, z + d);
  glVertex3f(x + w, y + h, z + d);
  glVertex3f(x, y + h, z + d);

  // Back
  glVertex3f(x, y, z);
  glVertex3f(x, y + h, z);
  glVertex3f(x + w, y + h, z);
  glVertex3f(x + w, y, z);

  // Left
  glVertex3f(x, y, z);
  glVertex3f(x, y, z + d);
  glVertex3f(x, y + h, z + d);
  glVertex3f(x, y + h, z);

  // Right
  glVertex3f(x + w, y, z);
  glVertex3f(x + w, y + h, z);
  glVertex3f(x + w, y + h, z + d);
  glVertex3f(x + w, y, z + d);

  // Top
  glVertex3f(x, y + h, z);
  glVertex3f(x, y + h, z + d);
  glVertex3f(x + w, y + h, z + d);
  glVertex3f(x + w, y + h, z);

  // Bottom
  glVertex3f(x, y, z);
  glVertex3f(x + w, y, z);
  glVertex3f(x + w, y, z + d);
  glVertex3f(x, y, z + d);

  glEnd();
}

void Board::draw() const {
  const float WALL_HEIGHT = 2.0f;
  const float WALL_THICKNESS = 0.2f;

  int rows = static_cast<int>(m_cells.size());
  int cols = (rows > 0) ? static_cast<int>(m_cells[0].size()) : 0;

  for (int r = 0; r < rows; ++r) {
    for (int c = 0; c < cols; ++c) {
      const MazeCell& cell = m_cells[r][c];

      float x0 = c * m_tileSize;
      float z0 = r * m_tileSize;
      float x1 = x0 + m_tileSize;
      float z1 = z0 + m_tileSize;

      // Goal 렌더링
      if (cell.type == 3) {
        glColor3f(1.0f, 0.84f, 0.0f);
        drawCube(x0 + m_tileSize * 0.2f, 0.0f, z0 + m_tileSize * 0.2f,
                 m_tileSize * 0.6f, 1.5f, m_tileSize * 0.6f);
      }

      // 바닥
      glColor3f(0.2f, 0.2f, 0.2f);
      glBegin(GL_QUADS);
        glVertex3f(x0, 0.0f, z0);
        glVertex3f(x1, 0.0f, z0);
        glVertex3f(x1, 0.0f, z1);
        glVertex3f(x0, 0.0f, z1);
      glEnd();

      // 벽
      glColor3f(0.3f, 0.3f, 0.3f);

      if (cell.wallUp) {
        drawCube(x0, 0.0f, z0, m_tileSize, WALL_HEIGHT, WALL_THICKNESS);
      }
      if (cell.wallDown) {
        drawCube(x0, 0.0f, z1 - WALL_THICKNESS, m_tileSize, WALL_HEIGHT, WALL_THICKNESS);
      }
      if (cell.wallLeft) {
        drawCube(x0, 0.0f, z0, WALL_THICKNESS, WALL_HEIGHT, m_tileSize);
      }
      if (cell.wallRight) {
        drawCube(x1 - WALL_THICKNESS, 0.0f, z0, WALL_THICKNESS, WALL_HEIGHT, m_tileSize);
      }
    }
  }
}
