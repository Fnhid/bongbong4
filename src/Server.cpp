#include "Server.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>

Server::Server() : m_gameTime(0.0f) {}

bool Server::isInside(int r, int c) const {
  return (r >= 0 && r < m_rows && c >= 0 && c < m_cols);
}

class UnionFind {
 private:
  std::vector<int> parent;
  std::vector<int> rank;

 public:
  UnionFind(int n) : parent(n), rank(n, 0) {
    for (int i = 0; i < n; i++) {
      parent[i] = i;
    }
  }

  int find(int x) {
    if (parent[x] != x) {
      parent[x] = find(parent[x]);
    }
    return parent[x];
  }

  bool unite(int x, int y) {
    int rootX = find(x);
    int rootY = find(y);

    if (rootX == rootY) return false;

    if (rank[rootX] < rank[rootY]) {
      parent[rootX] = rootY;
    } else if (rank[rootX] > rank[rootY]) {
      parent[rootY] = rootX;
    } else {
      parent[rootY] = rootX;
      rank[rootX]++;
    }
    return true;
  }
};

void Server::generateMaze(int rows, int cols) {
  m_rows = rows;
  m_cols = cols;
  m_cells.clear();
  m_cells.resize(rows);

  for (int r = 0; r < rows; r++) {
    m_cells[r].resize(cols);
    for (int c = 0; c < cols; c++) {
      m_cells[r][c] = MazeCell();
    }
  }

  auto seed = static_cast<unsigned int>(
      std::chrono::steady_clock::now().time_since_epoch().count());
  std::mt19937 rng(seed);

  auto cellIndex = [cols](int r, int c) { return r * cols + c; };

  struct Edge {
    int r1, c1;
    int r2, c2;
    int weight;
  };

  std::vector<Edge> edges;
  std::uniform_int_distribution<int> weightDist(0, 100000);

  for (int r = 0; r < rows; r++) {
    for (int c = 0; c < cols - 1; c++) {
      edges.push_back({r, c, r, c + 1, weightDist(rng)});
    }
  }

  for (int r = 0; r < rows - 1; r++) {
    for (int c = 0; c < cols; c++) {
      edges.push_back({r, c, r + 1, c, weightDist(rng)});
    }
  }

  std::sort(edges.begin(), edges.end(),
            [](const Edge& a, const Edge& b) { return a.weight < b.weight; });

  UnionFind uf(rows * cols);

  for (const Edge& edge : edges) {
    int idx1 = cellIndex(edge.r1, edge.c1);
    int idx2 = cellIndex(edge.r2, edge.c2);

    if (uf.unite(idx1, idx2)) {
      MazeCell& cell1 = m_cells[edge.r1][edge.c1];
      MazeCell& cell2 = m_cells[edge.r2][edge.c2];

      if (edge.r1 == edge.r2) {
        if (edge.c1 < edge.c2) {
          cell1.wallRight = false;
          cell2.wallLeft = false;
        } else {
          cell1.wallLeft = false;
          cell2.wallRight = false;
        }
      } else {
        if (edge.r1 < edge.r2) {
          cell1.wallDown = false;
          cell2.wallUp = false;
        } else {
          cell1.wallUp = false;
          cell2.wallDown = false;
        }
      }
    }
  }

  m_goalRow = rows - 1;
  m_goalCol = cols - 1;
  m_cells[m_goalRow][m_goalCol].type = 3;

  std::uniform_int_distribution<int> distR(0, rows - 1);
  std::uniform_int_distribution<int> distC(0, cols - 1);

  // 이전 goal 흔적 제거
  for (int r = 0; r < rows; ++r) {
    for (int c = 0; c < cols; ++c) {
      if (m_cells[r][c].type == 3) m_cells[r][c].type = 0;
    }
  }

  // (0,0)과 너무 가까운 곳은 피하고, 최소한 한 방향 이상은 뚫린 칸으로 선택
  while (true) {
    int gr = distR(rng);
    int gc = distC(rng);

    if (gr == 0 && gc == 0) continue;  // 시작 위치 피하기

    MazeCell& cell = m_cells[gr][gc];
    int openCount = 0;
    if (!cell.wallUp) openCount++;
    if (!cell.wallDown) openCount++;
    if (!cell.wallLeft) openCount++;
    if (!cell.wallRight) openCount++;

    if (openCount >= 1) {  // 막힌 방(사방이 벽) 아니면 OK
      m_goalRow = gr;
      m_goalCol = gc;
      cell.type = 3;
      break;
    }
  }

  m_items.clear();
  m_cellToItemId.clear();
  m_nextItemId = 0;

  // Speed 아이템
  for (int i = 0; i < 15; ++i) {
    int rr = distR(rng);
    int cc = distC(rng);
    if ((rr == 0 && cc == 0) || (rr == m_goalRow && cc == m_goalCol)) continue;
    if (m_cells[rr][cc].type != 0) continue;

    m_cells[rr][cc].type = 2;
    m_items.push_back({m_nextItemId, rr, cc, 2, true});
    m_cellToItemId[cellKey(rr, cc)] = m_nextItemId;
    m_nextItemId++;
  }

  // Vision 아이템
  for (int i = 0; i < 15; ++i) {
    int rr = distR(rng);
    int cc = distC(rng);
    if ((rr == 0 && cc == 0) || (rr == m_goalRow && cc == m_goalCol)) continue;
    if (m_cells[rr][cc].type != 0) continue;

    m_cells[rr][cc].type = 4;
    m_items.push_back({m_nextItemId, rr, cc, 4, true});
    m_cellToItemId[cellKey(rr, cc)] = m_nextItemId;
    m_nextItemId++;
  }

  m_gameOver = false;
  m_winnerId = -1;

  std::cout << "[Server] Maze generated (Kruskal): " << rows << "x" << cols
            << "\n";
}

int Server::addPlayer(const std::string& name) {
  int newId = static_cast<int>(m_players.size());
  PlayerState ps;

  ps.id = newId;
  ps.name = name;
  ps.row = 0;
  ps.col = 0;
  ps.x = 0.0f;
  ps.y = 0.5f;
  ps.z = 0.0f;
  ps.speed = 1.0f;
  ps.visibility = 15.0f;
  ps.connected = true;
  ps.speedTimer = 0.0f;
  ps.visionTimer = 0.0f;
  ps.isMoving = false;
  ps.lastInputTime = 0.0f;

  m_players[newId] = ps;
  return newId;
}

bool Server::isReady() const { return (m_players.size() == 2); }

void Server::startGame() {
  if (!isReady()) return;

  auto it0 = m_players.find(0);
  auto it1 = m_players.find(1);

  const float CELL_SIZE = 5.0f;

  int spawnR0 = m_rows / 2;
  int spawnC0 = m_cols / 2;

  auto isGoodSpawn = [&](int r, int c) {
    MazeCell& cell = m_cells[r][c];
    int openCount = 0;
    if (!cell.wallUp) openCount++;
    if (!cell.wallDown) openCount++;
    if (!cell.wallLeft) openCount++;
    if (!cell.wallRight) openCount++;
    return openCount >= 2;
  };

  bool found = false;
  for (int radius = 0; radius < 20 && !found; radius++) {
    for (int dr = -radius; dr <= radius && !found; dr++) {
      for (int dc = -radius; dc <= radius && !found; dc++) {
        int r = spawnR0 + dr;
        int c = spawnC0 + dc;
        if (!isInside(r, c)) continue;

        if (isGoodSpawn(r, c)) {
          spawnR0 = r;
          spawnC0 = c;
          found = true;
        }
      }
    }
  }

  int spawnR1 = m_rows - 5;
  int spawnC1 = m_cols - 5;

  if (it0 != m_players.end()) {
    it0->second.row = spawnR0;
    it0->second.col = spawnC0;
    it0->second.x = (spawnC0 + 0.5f) * CELL_SIZE;
    it0->second.z = (spawnR0 + 0.5f) * CELL_SIZE;
    it0->second.y = 0.5f;
  }
  if (it1 != m_players.end()) {
    it1->second.row = spawnR1;
    it1->second.col = spawnC1;
    it1->second.x = (spawnC1 + 0.5f) * CELL_SIZE;
    it1->second.z = (spawnR1 + 0.5f) * CELL_SIZE;
    it1->second.y = 0.5f;
  }

  std::cout << "[Server] Game started. P0(" << spawnR0 << "," << spawnC0
            << "), P1(" << spawnR1 << "," << spawnC1 << ")\n";
}

bool Server::canMoveTo(float x, float z, float cellSize) const {
  const float PLAYER_RADIUS = 0.6f;
  const float WALL_THICKNESS = 0.3f;

  int centerRow = static_cast<int>(z / cellSize);
  int centerCol = static_cast<int>(x / cellSize);

  if (!isInside(centerRow, centerCol)) return false;

  float leftX = x - PLAYER_RADIUS;
  float rightX = x + PLAYER_RADIUS;
  float topZ = z - PLAYER_RADIUS;
  float bottomZ = z + PLAYER_RADIUS;

  int leftCol = static_cast<int>(leftX / cellSize);
  int rightCol = static_cast<int>(rightX / cellSize);
  int topRow = static_cast<int>(topZ / cellSize);
  int bottomRow = static_cast<int>(bottomZ / cellSize);

  for (int r = topRow; r <= bottomRow; r++) {
    for (int c = leftCol; c <= rightCol; c++) {
      if (!isInside(r, c)) return false;

      const MazeCell& cell = m_cells[r][c];

      float cellMinX = c * cellSize;
      float cellMaxX = (c + 1) * cellSize;
      float cellMinZ = r * cellSize;
      float cellMaxZ = (r + 1) * cellSize;

      if (cell.wallUp) {
        float wallMaxZ = cellMinZ + WALL_THICKNESS;
        if (topZ < wallMaxZ) return false;
      }

      if (cell.wallDown) {
        float wallMinZ = cellMaxZ - WALL_THICKNESS;
        if (bottomZ > wallMinZ) return false;
      }

      if (cell.wallLeft) {
        float wallMaxX = cellMinX + WALL_THICKNESS;
        if (leftX < wallMaxX) return false;
      }

      if (cell.wallRight) {
        float wallMinX = cellMaxX - WALL_THICKNESS;
        if (rightX > wallMinX) return false;
      }
    }
  }

  return true;
}

void Server::handleItemIfAny(PlayerState& p) {
  const float CELL_SIZE = 5.0f;
  const float PICKUP_RADIUS = 1.5f;
  int key = cellKey(p.row, p.col);
  auto it = m_cellToItemId.find(key);
  if (it == m_cellToItemId.end()) return;

  int itemId = it->second;
  Item& item = m_items[itemId];
  if (!item.active) return;

  float itemWorldX = (item.col + 0.5f) * CELL_SIZE;
  float itemWorldZ = (item.row + 0.5f) * CELL_SIZE;

  float dx = p.x - itemWorldX;
  float dz = p.z - itemWorldZ;
  float distance = std::sqrt(dx * dx + dz * dz);

  if (distance > PICKUP_RADIUS) return;

  if (item.type == 2) {
    p.speed = 2.0f;
    p.speedTimer = 5.0f;
    item.active = false;
    m_cells[p.row][p.col].type = 0;
    m_cellToItemId.erase(it);

    std::cout << "[Server] Player " << p.id << " picked SPEED (item " << itemId
              << ")\n";

  } else if (item.type == 4) {
    float baseVisibility = 15.0f + (m_gameTime * 0.3f);
    if (baseVisibility > 35.0f) baseVisibility = 35.0f;
    p.visibility = baseVisibility + 8.0f;
    p.visionTimer = 5.0f;
    item.active = false;
    m_cells[p.row][p.col].type = 0;
    m_cellToItemId.erase(it);

    std::cout << "[Server] Player " << p.id << " picked VISION (item " << itemId
              << ")\n";
  }
}

void Server::handleGoalIfAny(PlayerState& p) {
  if (m_gameOver) return;
  const float CELL_SIZE = 5.0f;
  const float GOAL_RADIUS = 2.0f;
  float goalWorldX = (m_goalCol + 0.5f) * CELL_SIZE;
  float goalWorldZ = (m_goalRow + 0.5f) * CELL_SIZE;

  float dx = p.x - goalWorldX;
  float dz = p.z - goalWorldZ;
  float distance = std::sqrt(dx * dx + dz * dz);

  if (distance > GOAL_RADIUS) return;
  if (p.row == m_goalRow && p.col == m_goalCol) {
    m_gameOver = true;
    m_winnerId = p.id;
    std::cout << "[Server] Player " << p.id << " reached GOAL. GAME OVER\n";
  }
}

void Server::handleMoveRequest(int playerId, Direction dir) {
  auto it = m_players.find(playerId);
  if (it == m_players.end()) return;

  PlayerState& p = it->second;
  p.currentDirection = dir;
  p.isMoving = true;
  p.lastInputTime = m_gameTime;
}

void Server::update(float deltaTime) {
  const float MOVE_SPEED = 8.0f;
  const float CELL_SIZE = 5.0f;
  const float INPUT_TIMEOUT = 0.15f;
  const float VISIBILITY_GROWTH_RATE = 0.3f;
  const float MAX_VISIBILITY = 35.0f;

  m_gameTime += deltaTime;

  for (auto& kv : m_players) {
    PlayerState& p = kv.second;

    bool hasRecentInput = (m_gameTime - p.lastInputTime) < INPUT_TIMEOUT;

    if (p.isMoving && hasRecentInput) {
      float moveAmount = MOVE_SPEED * deltaTime * p.speed;

      float targetX = p.x;
      float targetZ = p.z;

      switch (p.currentDirection) {
        case Direction::Up:
          targetZ -= moveAmount;
          break;
        case Direction::Down:
          targetZ += moveAmount;
          break;
        case Direction::Left:
          targetX -= moveAmount;
          break;
        case Direction::Right:
          targetX += moveAmount;
          break;
      }

      if (canMoveTo(targetX, targetZ, CELL_SIZE)) {
        p.x = targetX;
        p.z = targetZ;

        p.row = static_cast<int>((p.z / CELL_SIZE));
        p.col = static_cast<int>((p.x / CELL_SIZE));

        if (p.row < 0) p.row = 0;
        if (p.row >= m_rows) p.row = m_rows - 1;
        if (p.col < 0) p.col = 0;
        if (p.col >= m_cols) p.col = m_cols - 1;

        handleItemIfAny(p);
        handleGoalIfAny(p);
      }
    } else if (!hasRecentInput) {
      p.isMoving = false;
    }

    if (p.speedTimer > 0.0f) {
      p.speedTimer -= deltaTime;
      if (p.speedTimer <= 0.0f) {
        p.speedTimer = 0.0f;
        p.speed = 1.0f;
      }
    }

    if (p.visionTimer > 0.0f) {
      p.visionTimer -= deltaTime;
      if (p.visionTimer <= 0.0f) {
        float baseVisibility = 15.0f + (m_gameTime * VISIBILITY_GROWTH_RATE);
        if (baseVisibility > MAX_VISIBILITY) {
          baseVisibility = MAX_VISIBILITY;
        }
        p.visibility = baseVisibility;
      }
    }
  }
}

ServerSnapshot Server::getSnapshotFor(int playerId) const {
  ServerSnapshot snap;
  snap.cells = m_cells;

  auto itMe = m_players.find(playerId);
  auto itOther = m_players.find(1 - playerId);

  if (itMe != m_players.end()) {
    snap.myRow = itMe->second.row;
    snap.myCol = itMe->second.col;
    snap.myX = itMe->second.x;
    snap.myY = itMe->second.y;
    snap.myZ = itMe->second.z;
    snap.myVisibility = itMe->second.visibility;
  }

  if (itOther != m_players.end()) {
    snap.otherRow = itOther->second.row;
    snap.otherCol = itOther->second.col;
    snap.otherX = itOther->second.x;
    snap.otherY = itOther->second.y;
    snap.otherZ = itOther->second.z;
  }

  // 활성 아이템만 추가
  int totalItems = (int)m_items.size();
  int activeItems = 0;

  for (const auto& item : m_items) {
    if (item.active) {
      snap.activeItemIds.push_back(item.id);
      activeItems++;
    }
  }

  // 디버그 출력
  static int logCount = 0;
  if (logCount % 60 == 0) {
    std::cout << "[Server] getSnapshotFor: totalItems=" << totalItems
              << " activeItems=" << activeItems << "\n";

    // 처음 3개 아이템 상태 출력
    for (int i = 0; i < std::min(3, (int)m_items.size()); ++i) {
      std::cout << "  Item " << m_items[i].id
                << ": active=" << m_items[i].active << "\n";
    }
  }
  logCount++;
  return snap;
}
