#include "MazeGame.h"

MazeGame::MazeGame()
    : m_myX(0), m_myY(0.5f), m_myZ(0)
    , m_otherX(0), m_otherY(0.5f), m_otherZ(0)
    , m_tileSize(1.0f)
{
    m_mySphere.setColor(0.0f, 1.0f, 0.0f);
    m_mySphere.setRadius(0.6f);

    m_otherSphere.setColor(1.0f, 0.0f, 0.0f);
    m_otherSphere.setRadius(0.6f);
}

void MazeGame::setMaze(const std::vector<std::vector<MazeCell>>& cells, float tileSize) {
    m_tileSize = tileSize;
    m_board.setCells(cells, tileSize);
}

void MazeGame::applySnapshot(const ServerSnapshot& snap, int myId) {
    // 사용 안 함 (연속 좌표로 대체)
}

void MazeGame::setMyPosition(float x, float y, float z) {
    m_myX = x;
    m_myY = y;
    m_myZ = z;
    m_mySphere.setPosition(x, y, z);
}

void MazeGame::setOtherPosition(float x, float y, float z) {
    m_otherX = x;
    m_otherY = y;
    m_otherZ = z;
    m_otherSphere.setPosition(x, y, z);
}

Vec3 MazeGame::getMyWorldCenter() const {
    return Vec3(m_myX, m_myY, m_myZ);
}

void MazeGame::draw() {
    m_board.draw();
    m_mySphere.draw();
    m_otherSphere.draw();
}

void MazeGame::clearItemAtWorldPos(float x, float z) {
    // 서버에서 쓰는 셀 크기와 맞춰야 함
    const float cellSize = m_tileSize * 5.0f;  // 현재 Board에서 쓰는 값과 동일하게

    int row = static_cast<int>((z / cellSize) + 0.5f);
    int col = static_cast<int>((x / cellSize) + 0.5f);

    m_board.clearItemAt(row, col);
}
