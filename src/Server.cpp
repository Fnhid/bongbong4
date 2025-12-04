#include "Server.h"
#include <algorithm>
#include <chrono>
#include <iostream>
#include <cmath>
#include <random>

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

  for (int i = 0; i < 8; ++i) {
    int rr = distR(rng);
    int cc = distC(rng);
    if ((rr == 0 && cc == 0) || (rr == m_goalRow && cc == m_goalCol)) continue;
    if (m_cells[rr][cc].type != 0) continue;
    m_cells[rr][cc].type = 2;
  }

  for (int i = 0; i < 4; ++i) {
    int rr = distR(rng);
    int cc = distC(rng);
    if ((rr == 0 && cc == 0) || (rr == m_goalRow && cc == m_goalCol)) continue;
    if (m_cells[rr][cc].type != 0) continue;
    m_cells[rr][cc].type = 4;
  }

  m_gameOver = false;
  m_winnerId = -1;

  std::cout << "[Server] Maze generated (Kruskal): " << rows << "x" << cols << "\n";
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

bool Server::isReady() const {
  return (m_players.size() == 2);
}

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
  const float PLAYER_RADIUS = 0.6f;  // ✅ Sphere 반지름과 동일
  const float WALL_THICKNESS = 0.3f;

  // 플레이어가 속한 셀 확인
  int centerRow = static_cast<int>(z / cellSize);
  int centerCol = static_cast<int>(x / cellSize);

  if (!isInside(centerRow, centerCol)) return false;

  // 플레이어의 바운딩 박스
  float leftX = x - PLAYER_RADIUS;
  float rightX = x + PLAYER_RADIUS;
  float topZ = z - PLAYER_RADIUS;
  float bottomZ = z + PLAYER_RADIUS;

  // 영향받는 셀들 계산
  int leftCol = static_cast<int>(leftX / cellSize);
  int rightCol = static_cast<int>(rightX / cellSize);
  int topRow = static_cast<int>(topZ / cellSize);
  int bottomRow = static_cast<int>(bottomZ / cellSize);

  // 각 셀의 벽과 충돌 체크
  for (int r = topRow; r <= bottomRow; r++) {
    for (int c = leftCol; c <= rightCol; c++) {
      if (!isInside(r, c)) return false;

      const MazeCell& cell = m_cells[r][c];

      // 셀의 실제 경계 (벽 두께 고려)
      float cellMinX = c * cellSize;
      float cellMaxX = (c + 1) * cellSize;
      float cellMinZ = r * cellSize;
      float cellMaxZ = (r + 1) * cellSize;

      // 위쪽 벽 충돌 (z 최소값)
      if (cell.wallUp) {
        float wallMaxZ = cellMinZ + WALL_THICKNESS;
        if (topZ < wallMaxZ) {
          return false;
        }
      }

      // 아래쪽 벽 충돌
      if (cell.wallDown) {
        float wallMinZ = cellMaxZ - WALL_THICKNESS;
        if (bottomZ > wallMinZ) {
          return false;
        }
      }

      // 왼쪽 벽 충돌
      if (cell.wallLeft) {
        float wallMaxX = cellMinX + WALL_THICKNESS;
        if (leftX < wallMaxX) {
          return false;
        }
      }

      // 오른쪽 벽 충돌
      if (cell.wallRight) {
        float wallMinX = cellMaxX - WALL_THICKNESS;
        if (rightX > wallMinX) {
          return false;
        }
      }
    }
  }

  return true;
}

void Server::handleItemIfAny(PlayerState& p) {
    MazeCell& cell = m_cells[p.row][p.col];

    // 공용 RNG (정적)
    static std::mt19937 rng(static_cast<unsigned int>(
        std::chrono::steady_clock::now().time_since_epoch().count()));
    static std::uniform_int_distribution<int> coin(0, 1);

    if (cell.type == 2) {  // 속도 아이템
        cell.type = 0;

        bool speedUp = (coin(rng) == 0);

        if (speedUp) {
            p.speed = 2.0f;       // 빨라짐
        } else {
            p.speed = 0.5f;       // 느려짐
        }

        p.speedTimer = 5.0f;
        std::cout << "[Server] Player " << p.id
                  << (speedUp ? " SPEED UP" : " SPEED DOWN") << "\n";
    }
    else if (cell.type == 4) {  // 시야 아이템
        cell.type = 0;

        // 현재 게임 시간 기준 기본 시야
        const float VISIBILITY_GROWTH_RATE = 0.3f;
        const float MAX_VISIBILITY = 35.0f;
        float baseVisibility = 15.0f + (m_gameTime * VISIBILITY_GROWTH_RATE);
        if (baseVisibility > MAX_VISIBILITY) baseVisibility = MAX_VISIBILITY;

        bool widen = (coin(rng) == 0);

        if (widen) {
            p.visibility = baseVisibility + 8.0f;   // 넓어짐
        } else {
            float v = baseVisibility - 8.0f;        // 좁아짐
            if (v < 5.0f) v = 5.0f;                 // 너무 안 보이면 답답하니까 하한
            p.visibility = v;
        }

        p.visionTimer = 5.0f;
        std::cout << "[Server] Player " << p.id
                  << (widen ? " VISION UP" : " VISION DOWN")
                  << " (vis=" << p.visibility << ")\n";
    }
}


void Server::handleGoalIfAny(PlayerState& p) {
  if (m_gameOver) return;

  const float CELL_SIZE = 5.0f;

  float goalX = (m_goalCol + 0.5f) * CELL_SIZE;
  float goalZ = (m_goalRow + 0.5f) * CELL_SIZE;

  float dx = p.x - goalX;
  float dz = p.z - goalZ;
  float dist2 = dx*dx + dz*dz;

  // 골 칸 중심에서 반 셀 정도 이내로 들어오면 승리로 처리
  float threshold = CELL_SIZE * 0.5f;
  if (dist2 <= threshold * threshold) {
    m_gameOver = true;
    m_winnerId = p.id;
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
  const float VISIBILITY_GROWTH_RATE = 0.3f;  // ✅ 0.5 → 0.3 (느리게)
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
        case Direction::Up:    targetZ -= moveAmount; break;
        case Direction::Down:  targetZ += moveAmount; break;
        case Direction::Left:  targetX -= moveAmount; break;
        case Direction::Right: targetX += moveAmount; break;
      }

      if (canMoveTo(targetX, targetZ, CELL_SIZE)) {
        p.x = targetX;
        p.z = targetZ;

        p.row = static_cast<int>((p.z / CELL_SIZE) + 0.5f);
        p.col = static_cast<int>((p.x / CELL_SIZE) + 0.5f);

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
      float baseVisibility = 15.0f + (m_gameTime * VISIBILITY_GROWTH_RATE);  // ✅ 8.0 → 15.0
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
    const auto &me = itMe->second;
    snap.myRow = me.row;
    snap.myCol = me.col;
    snap.myX = me.x;
    snap.myY = me.y;
    snap.myZ = me.z;
    snap.myVisibility = me.visibility;
    snap.mySpeedTimer  = me.speedTimer;   // ✅
    snap.myVisionTimer = me.visionTimer; // ✅
}
  if (itOther != m_players.end()) {
    snap.otherRow = itOther->second.row;
    snap.otherCol = itOther->second.col;
    snap.otherX = itOther->second.x;
    snap.otherY = itOther->second.y;
    snap.otherZ = itOther->second.z;
  }
  return snap;
}
