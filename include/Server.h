#pragma once
#include <vector>
#include <unordered_map>
#include <string>
#include <random>      

#include "MazeTypes.h"

struct PlayerState {
    int         id         = -1;
    std::string name;
    int         row        = 0;
    int         col        = 0;

    float speed      = 1.0f;
    float visibility = 8.0f;
    bool  connected  = false;

    float speedTimer  = 0.0f;
    float visionTimer = 0.0f;
};

class Server {

private:
  int m_rows  = 0;
  int m_cols  = 0;
  std::vector<std::vector<MazeCell>> m_cells;

  int m_goalRow = 0;
  int m_goalCol = 0;

  std::unordered_map<int, PlayerState> m_players;

  bool m_gameOver = false;
  int  m_winnerId = -1;

  bool isInside(int r, int c) const;

  void handleItemIfAny(PlayerState& p);
  void handleGoalIfAny(PlayerState& p);

  // DFS maze generation (��� �Լ�)
  void carveDFS(int r, int c,
                std::vector<std::vector<bool>>& visited,
                std::mt19937& rng);
  static const int PORT = 12345;

public:
    Server();

    void generateMaze(int rows, int cols);
    int runServer();
    int  addPlayer(const std::string& name);
    bool isReady() const;
    void startGame();

    void handleMoveRequest(int playerId, Direction dir);
    void update(float deltaTime);

    ServerSnapshot getSnapshotFor(int playerId) const;

    bool isGameOver() const { return m_gameOver; }
    int  winnerId()  const { return m_winnerId; }

};
