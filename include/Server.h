#pragma once
#include <random>
#include <string>
#include <unordered_map>
#include <vector>

#include "MazeTypes.h"

class Server {
 private:
  int m_rows = 0;
  int m_cols = 0;
  std::vector<std::vector<MazeCell>> m_cells;

  int m_goalRow = 0;
  int m_goalCol = 0;

  std::unordered_map<int, PlayerState> m_players;

  bool m_gameOver = false;
  int m_winnerId = -1;

  float m_gameTime = 0.0f;

  bool isInside(int r, int c) const;
  bool canMoveTo(float x, float z, float cellSize) const;

  void handleItemIfAny(PlayerState& p);
  void handleGoalIfAny(PlayerState& p);

  std::vector<Item> m_items;
  std::unordered_map<int, int> m_cellToItemId;
  int m_nextItemId = 0;
  int cellKey(int row, int col) const { return row * m_cols + col; }

 public:
  Server();

  void generateMaze(int rows, int cols);

  int addPlayer(const std::string& name);
  bool isReady() const;
  void startGame();

  void handleMoveRequest(int playerId, Direction dir);
  void update(float deltaTime);

  ServerSnapshot getSnapshotFor(int playerId) const;

  const std::vector<Item>& getItems() const { return m_items; }
  void removeItem(int itemId);
  void handleItemPickup(int playerId, int itemId);
  bool isGameOver() const { return m_gameOver; }
  int winnerId() const { return m_winnerId; }
  void broadcast(const std::string& msg);

  int getRows() const { return m_rows; }
  int getCols() const { return m_cols; }
  const std::vector<std::vector<MazeCell>>& getCells() const { return m_cells; }
};
