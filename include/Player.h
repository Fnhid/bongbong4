#pragma once

#include <string>

// 격자 좌표용 작은 구조체
struct GridPos
{
    int row;
    int col;

    GridPos(int r = 0, int c = 0)
        : row(r), col(c) {}
};

class Player
{
public:
    Player();
    explicit Player(const std::string& name);

    // --- 이름 ---
    void setName(const std::string& name);
    const std::string& getName() const;

    // --- 격자 위치 (row, col) ---
    void setGridPosition(int row, int col);
    GridPos getGridPosition() const;
    int getRow() const;
    int getCol() const;

    // --- 시야(카메라 높이 같은 개념) ---
    void setVisibility(float v);
    float getVisibility() const;

    // --- 이동 속도 ---
    void setSpeed(float s);
    float getSpeed() const;

    // 아이템 효과가 끝났을 때 기본값으로 되돌릴 때 사용
    void resetStatus();

private:
    std::string m_name;
    GridPos     m_pos;

    float m_defaultVisibility;
    float m_defaultSpeed;

    float m_visibility;   // 현재 시야
    float m_speed;        // 현재 속도
};
#pragma once
