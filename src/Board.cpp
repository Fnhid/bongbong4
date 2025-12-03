#include "Board.h"

Board::Board()
    : m_tileSize(1.0f)
{
}

void Board::clearItemAt(int row, int col) {
    if (row < 0 || row >= static_cast<int>(m_cells.size())) return;
    if (m_cells[row].empty() || col < 0 || col >= static_cast<int>(m_cells[row].size())) return;

    int &t = m_cells[row][col].type;
    if (t == 2 || t == 4) {
        t = 0;
    }
}


void Board::setCells(const std::vector<std::vector<MazeCell>>& cells,
                     float tileSize)
{
    m_cells    = cells;
    m_tileSize = tileSize;
}

void Board::draw() const {
  if (m_cells.empty()) return;

  int rows = static_cast<int>(m_cells.size());
  int cols = static_cast<int>(m_cells[0].size());

  for (int r = 0; r < rows; ++r) {
    for (int c = 0; c < cols; ++c) {
      drawCell(r, c, m_cells[r][c]);
    }
  }
}

void Board::drawCell(int row, int col, const MazeCell& cell) const
{
    float cellSize = m_tileSize * 5.0f;
    float x = col * cellSize;
    float z = row * cellSize;
    float wallHeight = 3.5f;
    float wallThickness = 0.3f;

    // ===== 바닥 그리기 =====
    glColor3f(0.3f, 0.3f, 0.35f);
    glBegin(GL_QUADS);
    glVertex3f(x, 0.0f, z);
    glVertex3f(x + cellSize, 0.0f, z);
    glVertex3f(x + cellSize, 0.0f, z + cellSize);
    glVertex3f(x, 0.0f, z + cellSize);
    glEnd();

    // ===== 아이템 표시 =====
    if (cell.type == 2 || cell.type == 4 || cell.type == 3) {
        float itemSize = cellSize * 0.3f;
        float itemOffset = (cellSize - itemSize) * 0.5f;
        float yy = 0.3f;

        if (cell.type == 2)      glColor3f(1.0f, 1.0f, 0.0f);
        else if (cell.type == 4) glColor3f(0.0f, 0.7f, 1.0f);
        else if (cell.type == 3) glColor3f(0.0f, 1.0f, 0.0f);

        glBegin(GL_QUADS);
        glVertex3f(x + itemOffset, yy, z + itemOffset);
        glVertex3f(x + itemOffset + itemSize, yy, z + itemOffset);
        glVertex3f(x + itemOffset + itemSize, yy, z + itemOffset + itemSize);
        glVertex3f(x + itemOffset, yy, z + itemOffset + itemSize);
        glEnd();
    }

    // ===== 벽 그리기 (두껍게) =====
    glColor3f(0.6f, 0.5f, 0.4f);

    // 위쪽 벽
    if (cell.wallUp) {
        // 앞면
        glBegin(GL_QUADS);
        glVertex3f(x, 0.0f, z);
        glVertex3f(x + cellSize, 0.0f, z);
        glVertex3f(x + cellSize, wallHeight, z);
        glVertex3f(x, wallHeight, z);
        glEnd();

        // 뒷면
        glBegin(GL_QUADS);
        glVertex3f(x, 0.0f, z + wallThickness);
        glVertex3f(x + cellSize, 0.0f, z + wallThickness);
        glVertex3f(x + cellSize, wallHeight, z + wallThickness);
        glVertex3f(x, wallHeight, z + wallThickness);
        glEnd();

        // 위면
        glBegin(GL_QUADS);
        glVertex3f(x, wallHeight, z);
        glVertex3f(x + cellSize, wallHeight, z);
        glVertex3f(x + cellSize, wallHeight, z + wallThickness);
        glVertex3f(x, wallHeight, z + wallThickness);
        glEnd();

        // 왼쪽 옆면
        glBegin(GL_QUADS);
        glVertex3f(x, 0.0f, z);
        glVertex3f(x, 0.0f, z + wallThickness);
        glVertex3f(x, wallHeight, z + wallThickness);
        glVertex3f(x, wallHeight, z);
        glEnd();

        // 오른쪽 옆면
        glBegin(GL_QUADS);
        glVertex3f(x + cellSize, 0.0f, z);
        glVertex3f(x + cellSize, 0.0f, z + wallThickness);
        glVertex3f(x + cellSize, wallHeight, z + wallThickness);
        glVertex3f(x + cellSize, wallHeight, z);
        glEnd();
    }

    // 아래쪽 벽
    if (cell.wallDown) {
        float zz = z + cellSize;

        // 앞면
        glBegin(GL_QUADS);
        glVertex3f(x, 0.0f, zz - wallThickness);
        glVertex3f(x + cellSize, 0.0f, zz - wallThickness);
        glVertex3f(x + cellSize, wallHeight, zz - wallThickness);
        glVertex3f(x, wallHeight, zz - wallThickness);
        glEnd();

        // 뒷면
        glBegin(GL_QUADS);
        glVertex3f(x, 0.0f, zz);
        glVertex3f(x + cellSize, 0.0f, zz);
        glVertex3f(x + cellSize, wallHeight, zz);
        glVertex3f(x, wallHeight, zz);
        glEnd();

        // 위면
        glBegin(GL_QUADS);
        glVertex3f(x, wallHeight, zz - wallThickness);
        glVertex3f(x + cellSize, wallHeight, zz - wallThickness);
        glVertex3f(x + cellSize, wallHeight, zz);
        glVertex3f(x, wallHeight, zz);
        glEnd();

        // 왼쪽 옆면
        glBegin(GL_QUADS);
        glVertex3f(x, 0.0f, zz - wallThickness);
        glVertex3f(x, 0.0f, zz);
        glVertex3f(x, wallHeight, zz);
        glVertex3f(x, wallHeight, zz - wallThickness);
        glEnd();

        // 오른쪽 옆면
        glBegin(GL_QUADS);
        glVertex3f(x + cellSize, 0.0f, zz - wallThickness);
        glVertex3f(x + cellSize, 0.0f, zz);
        glVertex3f(x + cellSize, wallHeight, zz);
        glVertex3f(x + cellSize, wallHeight, zz - wallThickness);
        glEnd();
    }

    // 왼쪽 벽
    if (cell.wallLeft) {
        // 앞면
        glBegin(GL_QUADS);
        glVertex3f(x, 0.0f, z);
        glVertex3f(x, 0.0f, z + cellSize);
        glVertex3f(x, wallHeight, z + cellSize);
        glVertex3f(x, wallHeight, z);
        glEnd();

        // 뒷면
        glBegin(GL_QUADS);
        glVertex3f(x + wallThickness, 0.0f, z);
        glVertex3f(x + wallThickness, 0.0f, z + cellSize);
        glVertex3f(x + wallThickness, wallHeight, z + cellSize);
        glVertex3f(x + wallThickness, wallHeight, z);
        glEnd();

        // 위면
        glBegin(GL_QUADS);
        glVertex3f(x, wallHeight, z);
        glVertex3f(x + wallThickness, wallHeight, z);
        glVertex3f(x + wallThickness, wallHeight, z + cellSize);
        glVertex3f(x, wallHeight, z + cellSize);
        glEnd();

        // 앞쪽 옆면
        glBegin(GL_QUADS);
        glVertex3f(x, 0.0f, z);
        glVertex3f(x + wallThickness, 0.0f, z);
        glVertex3f(x + wallThickness, wallHeight, z);
        glVertex3f(x, wallHeight, z);
        glEnd();

        // 뒤쪽 옆면
        glBegin(GL_QUADS);
        glVertex3f(x, 0.0f, z + cellSize);
        glVertex3f(x + wallThickness, 0.0f, z + cellSize);
        glVertex3f(x + wallThickness, wallHeight, z + cellSize);
        glVertex3f(x, wallHeight, z + cellSize);
        glEnd();
    }

    // 오른쪽 벽
    if (cell.wallRight) {
        float xx = x + cellSize;

        // 앞면
        glBegin(GL_QUADS);
        glVertex3f(xx - wallThickness, 0.0f, z);
        glVertex3f(xx - wallThickness, 0.0f, z + cellSize);
        glVertex3f(xx - wallThickness, wallHeight, z + cellSize);
        glVertex3f(xx - wallThickness, wallHeight, z);
        glEnd();

        // 뒷면
        glBegin(GL_QUADS);
        glVertex3f(xx, 0.0f, z);
        glVertex3f(xx, 0.0f, z + cellSize);
        glVertex3f(xx, wallHeight, z + cellSize);
        glVertex3f(xx, wallHeight, z);
        glEnd();

        // 위면
        glBegin(GL_QUADS);
        glVertex3f(xx - wallThickness, wallHeight, z);
        glVertex3f(xx, wallHeight, z);
        glVertex3f(xx, wallHeight, z + cellSize);
        glVertex3f(xx - wallThickness, wallHeight, z + cellSize);
        glEnd();

        // 앞쪽 옆면
        glBegin(GL_QUADS);
        glVertex3f(xx - wallThickness, 0.0f, z);
        glVertex3f(xx, 0.0f, z);
        glVertex3f(xx, wallHeight, z);
        glVertex3f(xx - wallThickness, wallHeight, z);
        glEnd();

        // 뒤쪽 옆면
        glBegin(GL_QUADS);
        glVertex3f(xx - wallThickness, 0.0f, z + cellSize);
        glVertex3f(xx, 0.0f, z + cellSize);
        glVertex3f(xx, wallHeight, z + cellSize);
        glVertex3f(xx - wallThickness, wallHeight, z + cellSize);
        glEnd();
    }
}
