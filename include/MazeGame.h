// MazeGame.h
#pragma once

#include <vector>
#include "Board.h"
#include "Sphere.h"
#include "Vec3.h"
#include "MazeTypes.h"

class MazeGame {
public:
    MazeGame();

    void setMaze(const std::vector<std::vector<MazeCell>>& cells,
                 float tileSize = 1.0f);

    void setMyGridPosition(int row, int col);
    void setOtherGridPosition(int row, int col);
    
    // 서버 스냅샷을 그대로 반영
    void applySnapshot(const ServerSnapshot& snap, int myPlayerId);

    void tryMoveMyPlayer(int dRow, int dCol);


    void draw() const;

    // 카메라가 따라갈 중심 위치
    Vec3 getMyWorldCenter() const;

    // 디버그용: 로컬에서만 플레이어 이동
    void moveMyPlayer(Direction dir);
    void onKeyPress(unsigned char key);

private:
    Board  m_board;
    
    Sphere m_mySphere;
    Sphere m_otherSphere;

    float m_tileSize;

    int   m_myRow, m_myCol;
    int   m_otherRow, m_otherCol;

    float m_originX = -5.0f;
    float m_originY = -5.0f;

    void gridToWorldCenter(int row, int col, float& x, float& y) const;

    bool canMove(int dRow, int dCol) const;

    Vec3 gridToWorld(int row, int col) const;

    Vec3 gridToWorldCenter() const;
};
