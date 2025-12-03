#pragma once

#include <string>

// ���� ��ǥ�� ���� ����ü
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

    // --- �̸� ---
    void setName(const std::string& name);
    const std::string& getName() const;

    // --- ���� ��ġ (row, col) ---
    void setGridPosition(int row, int col);
    GridPos getGridPosition() const;
    int getRow() const;
    int getCol() const;

    // --- �þ�(ī�޶� ���� ���� ����) ---
    void setVisibility(float v);
    float getVisibility() const;

    // --- �̵� �ӵ� ---
    void setSpeed(float s);
    float getSpeed() const;

    // ������ ȿ���� ������ �� �⺻������ �ǵ��� �� ���
    void resetStatus();

private:
    std::string m_name;
    GridPos     m_pos;

    float m_defaultVisibility;
    float m_defaultSpeed;

    float m_visibility;   // ���� �þ�
    float m_speed;        // ���� �ӵ�
};
#pragma once
