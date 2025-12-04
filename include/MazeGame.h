#ifndef MAZEGAME_H
#define MAZEGAME_H

#include "Board.h"
#include "Sphere.h"
#include "MazeTypes.h"
#include <map>
#include <vector>


class MazeGame {
private:
  Board m_board;
  Sphere m_mySphere;
  Sphere m_otherSphere;
  Sphere m_itemSphere;

  std::map<int, Item> m_items;

  float m_myX, m_myY, m_myZ;
  float m_otherX, m_otherY, m_otherZ;
  float m_tileSize;

public:
  MazeGame();

  void setMaze(const std::vector<std::vector<MazeCell>>& cells, float tileSize);
  void setMyPosition(float x, float y, float z);
  void setOtherPosition(float x, float y, float z);

  void addItem(int id, int row, int col, int type);
  void updateItemStates(const std::vector<int>& activeIds);

  Vec3 getMyWorldCenter() const;
  float getTileSize() const { return m_tileSize; }
  void draw();


};

#endif
