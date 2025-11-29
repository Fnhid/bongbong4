#include "MazeGame.h"
#include <iostream>

MazeGame::MazeGame()
    : m_tileSize(1.0f)
    , m_myRow(0), m_myCol(0)
    , m_otherRow(0), m_otherCol(0)
{
}

void MazeGame::setMaze(const std::vector<std::vector<MazeCell>>& cells,
                       float tileSize)
{
    m_tileSize = tileSize;
    m_board.setCells(cells, tileSize);
}

void MazeGame::setMyGridPosition(int row, int col)
{
    m_myRow = row;
    m_myCol = col;
    Vec3 pos = gridToWorld(row, col);
    m_mySphere.setPosition(pos.x, pos.y + 0.3f, pos.z);
}

void MazeGame::setOtherGridPosition(int row, int col)
{
    m_otherRow = row;
    m_otherCol = col;
    Vec3 pos = gridToWorld(row, col);
    m_otherSphere.setPosition(pos.x, pos.y + 0.3f, pos.z);
}

void MazeGame::applySnapshot(const ServerSnapshot& snap, int myPlayerId)
{
    // 미로 상태(벽/아이템/goal) 갱신
    m_board.setCells(snap.cells, m_tileSize);

    // 내/상대 위치 갱신
    if (myPlayerId == 0) {
        setMyGridPosition   (snap.myRow,    snap.myCol);
        setOtherGridPosition(snap.otherRow, snap.otherCol);
    } else {
        setMyGridPosition   (snap.otherRow, snap.otherCol);
        setOtherGridPosition(snap.myRow,    snap.myCol);
    }
}

void MazeGame::draw() const
{
    m_board.draw();
    m_mySphere.draw();
    m_otherSphere.draw();
}

Vec3 MazeGame::gridToWorld(int row, int col) const
{
    float x = col * m_tileSize + m_tileSize * 0.5f;
    float z = row * m_tileSize + m_tileSize * 0.5f;
    float y = 0.0f;
    return Vec3(x, y, z);
}

Vec3 MazeGame::getMyWorldCenter() const
{
    return gridToWorld(m_myRow, m_myCol);
}

// ---- 디버그용 로컬 이동 ----
void MazeGame::moveMyPlayer(Direction dir)
{
    int newRow = m_myRow;
    int newCol = m_myCol;

    switch (dir) {
    case Direction::Up:    --newRow; break;
    case Direction::Down:  ++newRow; break;
    case Direction::Left:  --newCol; break;
    case Direction::Right: ++newCol; break;
    }

    m_myRow = newRow;
    m_myCol = newCol;

    Vec3 pos = gridToWorld(m_myRow, m_myCol);
    m_mySphere.setPosition(pos.x, pos.y + 0.3f, pos.z);

    std::cout << "[LOCAL] move to (" << m_myRow << "," << m_myCol << ")\n";
}

void MazeGame::onKeyPress(unsigned char key)
{
    switch (key) {
    case 'w': case 'W': moveMyPlayer(Direction::Up);    break;
    case 's': case 'S': moveMyPlayer(Direction::Down);  break;
    case 'a': case 'A': moveMyPlayer(Direction::Left);  break;
    case 'd': case 'D': moveMyPlayer(Direction::Right); break;
    default: break;
    }
}
