#pragma once
#include <vector>
#include "MazeTypes.h"
#include "Board.h"
#include "Sphere.h"

class MazeGame {
public:
    MazeGame();

    void setMaze(const std::vector<std::vector<MazeCell>>& cells, float tileSize);
    void applySnapshot(const ServerSnapshot& snap, int myId);

    void setMyPosition(float x, float y, float z);
    void setOtherPosition(float x, float y, float z);

    Vec3 getMyWorldCenter() const;

    void clearItemAtWorldPos(float x, float z);


    void draw();

private:
    Board m_board;
    Sphere m_mySphere;
    Sphere m_otherSphere;

    float m_myX, m_myY, m_myZ;
    float m_otherX, m_otherY, m_otherZ;

    float m_tileSize;
};
