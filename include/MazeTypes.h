#pragma once
#include <vector>
#include <string>

enum class Direction {
  Up,
  Down,
  Left,
  Right
};

struct MazeCell {
  int type = 0;  // 0=empty, 1=wall, 2=speed, 3=goal, 4=vision

  bool wallUp    = true;
  bool wallDown  = true;
  bool wallLeft  = true;
  bool wallRight = true;

  MazeCell() = default;
};

struct PlayerState {
  int         id         = -1;
  std::string name;

  int         row        = 0;
  int         col        = 0;

  float       x          = 0.0f;
  float       y          = 0.5f;
  float       z          = 0.0f;

  float speed      = 1.0f;
  float visibility = 15.0f;
  bool  connected  = false;

  float speedTimer  = 0.0f;
  float visionTimer = 0.0f;

  Direction currentDirection = Direction::Up;
  bool isMoving = false;
  float lastInputTime = 0.0f;
};

struct ServerSnapshot {
  std::vector<std::vector<MazeCell>> cells;

  int myRow    = 0;
  int myCol    = 0;
  int otherRow = 0;
  int otherCol = 0;

  float myX = 0.0f, myY = 0.0f, myZ = 0.0f;
  float otherX = 0.0f, otherY = 0.0f, otherZ = 0.0f;

  float myVisibility = 15.0f;

  std::vector<int> activeItemIds;
};

struct Vec3 {
  float x, y, z;
  Vec3(float _x = 0, float _y = 0, float _z = 0) : x(_x), y(_y), z(_z) {}
};

struct Item {
  int id;
  int row;
  int col;
  int type;
  bool active;
};
