#include "Server.h"

#include <algorithm>
#include <chrono>
#include <iostream>

Server::Server() {}

bool Server::isInside(int r, int c) const {
  return (r >= 0 && r < m_rows && c >= 0 && c < m_cols);
}

// DFS로 길 파기
void Server::carveDFS(int r, int c, std::vector<std::vector<bool>>& visited,
                      std::mt19937& rng) {
  visited[r][c] = true;

  // 4방향 랜덤 순서
  std::vector<Direction> dirs = {Direction::Up, Direction::Down,
                                 Direction::Left, Direction::Right};
  std::shuffle(dirs.begin(), dirs.end(), rng);

  for (Direction d : dirs) {
    int nr = r;
    int nc = c;

    switch (d) {
      case Direction::Up:
        nr = r - 1;
        nc = c;
        break;
      case Direction::Down:
        nr = r + 1;
        nc = c;
        break;
      case Direction::Left:
        nr = r;
        nc = c - 1;
        break;
      case Direction::Right:
        nr = r;
        nc = c + 1;
        break;
    }

    if (!isInside(nr, nc)) continue;
    if (visited[nr][nc]) continue;

    // (r,c)와 (nr,nc) 사이의 벽 제거
    MazeCell& cur = m_cells[r][c];
    MazeCell& next = m_cells[nr][nc];

    switch (d) {
      case Direction::Up:
        cur.wallUp = false;
        next.wallDown = false;
        break;
      case Direction::Down:
        cur.wallDown = false;
        next.wallUp = false;
        break;
      case Direction::Left:
        cur.wallLeft = false;
        next.wallRight = false;
        break;
      case Direction::Right:
        cur.wallRight = false;
        next.wallLeft = false;
        break;
    }

    carveDFS(nr, nc, visited, rng);
  }
}

void Server::generateMaze(int rows, int cols) {
  //0.크기 저장
  m_rows = rows;
  m_cols = cols;

  //1.전체그리드 초기화(모든격자생성/ 다 막힌상태)
  m_cells.clear();
  m_cells.resize(rows);

  for (int r = 0; r < rows; r++) {
    m_cells[r].resize(cols);
    for (int c = 0; c < cols; c++) {
      m_cells[r][c] = MazeCell();  // ← 생성자 강제 적용
    }
  }

  // 🔧 디버그용: 벽 없는 평지로 테스트하고 싶으면 이 플래그를 true로
  const bool DEBUG_FLAT_MAZE = false;
  if (DEBUG_FLAT_MAZE) {
      // 모든 칸의 벽을 다 없애버림 → 어떤 방향으로도 이동 가능 (맵 범위만 체크)
      for (int r = 0; r < rows; ++r) {
          for (int c = 0; c < cols; ++c) {
              MazeCell& cell = m_cells[r][c];
              cell.wallUp    = false;
              cell.wallDown  = false;
              cell.wallLeft  = false;
              cell.wallRight = false;
              // type은 0(일반 바닥)으로 둠
          }
      }

      // goal, 아이템만 간단히 배치
      m_goalRow = rows - 1;
      m_goalCol = cols - 1;
      m_cells[m_goalRow][m_goalCol].type = 3;  // goal

      m_gameOver = false;
      m_winnerId = -1;

      std::cout << "[Server] Flat maze generated: " << rows << "x" << cols << "\n";
      return;  // 여기서 종료. 아래 DFS 미로 생성은 건너뜀
  }
  //2.DFS를 위한 방문 배열
  std::vector<std::vector<bool>> visited(rows, std::vector<bool>(cols, false));

  // 3.랜덤시드
  auto seed = static_cast<unsigned int>(
      std::chrono::steady_clock::now().time_since_epoch().count());
  std::mt19937 rng(seed);

  // 4.(0,0)에서 DFS 시작
  carveDFS(0, 0, visited, rng);

  // 5.goal = 오른쪽 아래
  m_goalRow = rows - 1;
  m_goalCol = cols - 1;
  m_cells[m_goalRow][m_goalCol].type = 3;  // goal

  // 6.랜덤 speed 아이템
  std::uniform_int_distribution<int> distR(0, rows - 1);
  std::uniform_int_distribution<int> distC(0, cols - 1);

  for (int i = 0; i < 8; ++i) {
    int rr = distR(rng);
    int cc = distC(rng);
    if ((rr == 0 && cc == 0) || (rr == m_goalRow && cc == m_goalCol)) continue;
    m_cells[rr][cc].type = 2;
  }

  // 7.랜덤 vision 아이템
  for (int i = 0; i < 4; ++i) {
    int rr = distR(rng);
    int cc = distC(rng);
    if ((rr == 0 && cc == 0) || (rr == m_goalRow && cc == m_goalCol)) continue;
    m_cells[rr][cc].type = 4;
  }
//8.게임 상태 초기호ㅏ
  m_gameOver = false;
  m_winnerId = -1;

  std::cout << "[Server] Maze generated: " << rows << "x" << cols << "\n";
}

int Server::addPlayer(const std::string& name) {
  int newId = static_cast<int>(m_players.size());
  PlayerState ps;

  ps.id = newId;
  ps.name = name;
  ps.row = 0;
  ps.col = 0;
  ps.speed = 1.0f;
  ps.visibility = 8.0f;
  ps.connected = true;
  ps.speedTimer = 0.0f;
  ps.visionTimer = 0.0f;

  m_players[newId] = ps;
  return newId;
}

bool Server::isReady() const { return (m_players.size() == 2); }

void Server::startGame() {
  if (!isReady()) return;

  auto it0 = m_players.find(0);
  auto it1 = m_players.find(1);

  // ----- P0 spawn: 중앙에서 열린 칸 찾기 -----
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

  // 중앙이 막혀 있으면 주변을 탐색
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

  // ----- P1 spawn: 오른쪽 아래 근처 -----
  int spawnR1 = m_rows - 5;
  int spawnC1 = m_cols - 5;

  // ----- 적용 -----
  if (it0 != m_players.end()) {
    it0->second.row = spawnR0;
    it0->second.col = spawnC0;
  }
  if (it1 != m_players.end()) {
    it1->second.row = spawnR1;
    it1->second.col = spawnC1;
  }

  std::cout << "[Server] Game started. P0(" << spawnR0 << "," << spawnC0
            << "), P1(" << spawnR1 << "," << spawnC1 << ")\n";
}

void Server::handleItemIfAny(PlayerState& p) {
  MazeCell& cell = m_cells[p.row][p.col];

  if (cell.type == 2) {
    cell.type = 0;
    p.speed = 2.0f;
    p.speedTimer = 5.0f;
    std::cout << "[Server] Player " << p.id << " picked SPEED.\n";
  } else if (cell.type == 4) {
    cell.type = 0;
    p.visibility = 16.0f;
    p.visionTimer = 5.0f;
    std::cout << "[Server] Player " << p.id << " picked VISION.\n";
  }
}

void Server::handleGoalIfAny(PlayerState& p) {
  if (m_gameOver) return;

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
  MazeCell& cell = m_cells[p.row][p.col];

  int newRow = p.row;
  int newCol = p.col;

  switch (dir) {
    case Direction::Up:
      if (cell.wallUp) return;
      newRow = p.row - 1;
      break;
    case Direction::Down:
      if (cell.wallDown) return;
      newRow = p.row + 1;
      break;
    case Direction::Left:
      if (cell.wallLeft) return;
      newCol = p.col - 1;
      break;
    case Direction::Right:
      std::cout << "[Debug] P" << playerId
            << " at (" << p.row << "," << p.col << ") wallRight="
            << cell.wallRight << "\n";
      if (cell.wallRight) return;
      newCol = p.col + 1;
      break;
  }

  if (!isInside(newRow, newCol)) return;

  p.row = newRow;
  p.col = newCol;

  handleItemIfAny(p);
  handleGoalIfAny(p);

  std::cout << "[Server] Player " << playerId << " -> (" << p.row << ","
            << p.col << ")\n";
}

void Server::update(float deltaTime) {
  for (auto& kv : m_players) {
    PlayerState& p = kv.second;

    if (p.speedTimer > 0.0f) {
      p.speedTimer -= deltaTime;
      if (p.speedTimer <= 0.0f) {
        p.speedTimer = 0.0f;
        p.speed = 1.0f;
        std::cout << "[Server] Player " << p.id << " SPEED expired.\n";
      }
    }
    if (p.visionTimer > 0.0f) {
      p.visionTimer -= deltaTime;
      if (p.visionTimer <= 0.0f) {
        p.visionTimer = 0.0f;
        p.visibility = 8.0f;
        std::cout << "[Server] Player " << p.id << " VISION expired.\n";
      }
    }
  }
}

ServerSnapshot Server::getSnapshotFor(int playerId) const {
  ServerSnapshot snap;
  snap.cells = m_cells;

  auto itMe = m_players.find(playerId);
  auto itOther = m_players.find(1 - playerId);  // 0↔1

  if (itMe != m_players.end()) {
    snap.myRow = itMe->second.row;
    snap.myCol = itMe->second.col;
  }
  if (itOther != m_players.end()) {
    snap.otherRow = itOther->second.row;
    snap.otherCol = itOther->second.col;
  }
  return snap;
}
