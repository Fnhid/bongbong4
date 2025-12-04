#include "MazeGame.h"
#include <iostream>

MazeGame::MazeGame()
    : m_myX(0), m_myY(0.5f), m_myZ(0)
    , m_otherX(0), m_otherY(0.5f), m_otherZ(0)
    , m_tileSize(1.0f)
{
    m_mySphere.setColor(0.0f, 1.0f, 0.0f);
    m_mySphere.setRadius(0.6f);

    m_otherSphere.setColor(1.0f, 0.0f, 0.0f);
    m_otherSphere.setRadius(0.6f);

    m_itemSphere.setRadius(0.4f);
}

void MazeGame::setMaze(const std::vector<std::vector<MazeCell>>& cells, float tileSize) {
    m_tileSize = tileSize;
    m_board.setCells(cells, tileSize);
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

void MazeGame::addItem(int id, int row, int col, int type) {
    m_items[id] = {id, row, col, type, true};
}

void MazeGame::updateItemStates(const std::vector<int>& activeIds) {
    // 모든 아이템 비활성화
    for (auto& kv : m_items) {
        kv.second.active = false;
    }

    // 활성 아이템만 활성화
    for (int id : activeIds) {
        auto it = m_items.find(id);
        if (it != m_items.end()) {
            it->second.active = true;
        }
    }

    int activeItemCount = 0;
    for (const auto& kv : m_items) {
        if (kv.second.active) activeItemCount++;
    }

    static int updateCount = 0;
    if (updateCount % 60 == 0) {  // 1초마다
        std::cout << "[MazeGame] updateItemStates: total=" << m_items.size()
                  << " active=" << activeItemCount << "\n";
    }
    updateCount++;
}

void MazeGame::draw() {
    m_board.draw();

    // 아이템 렌더링
    const float CELL_SIZE = 5.0f;
int drawnCount =0;
    for (const auto& kv : m_items) {
        if (!kv.second.active) continue;

        const Item& item = kv.second;
        float worldX = (item.col + 0.5f) * CELL_SIZE;
        float worldZ = (item.row + 0.5f) * CELL_SIZE;
        float worldY = 0.5f;

        if (item.type == 2) {
            m_itemSphere.setColor(0.0f, 0.5f, 1.0f);  // 파란색 (speed)
        } else if (item.type == 4) {
            m_itemSphere.setColor(1.0f, 1.0f, 0.0f);  // 노란색 (vision)
        }

        m_itemSphere.setPosition(worldX, worldY, worldZ);
        m_itemSphere.draw();
      drawnCount++;
    }
 static int frameCount = 0;
    if (frameCount % 120 == 0) {  // 2초마다
        std::cout << "[MazeGame::draw] Drew " << drawnCount << " items\n";
    }
    frameCount++;
    m_mySphere.draw();
    m_otherSphere.draw();
}
