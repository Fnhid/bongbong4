#pragma once
// MazeTypes.h
#pragma once
#include <vector>

// 한 칸(Cell)의 정보: 네 방향 벽 + 추가 타입
// type: 0=일반 바닥, 2=속도 아이템, 3=goal, 4=시야 아이템 ...
struct MazeCell {
    bool wallUp    = true;
    bool wallDown  = true;
    bool wallLeft  = true;
    bool wallRight = true;
    int  type      = 0;
};

enum class Direction {
    Up,
    Down,
    Left,
    Right
};

// 서버가 클라이언트에게 보내는 "현재 상태" 스냅샷
struct ServerSnapshot {
    std::vector<std::vector<MazeCell>> cells;
    int myRow    = 0;
    int myCol    = 0;
    int otherRow = 0;
    int otherCol = 0;
};
