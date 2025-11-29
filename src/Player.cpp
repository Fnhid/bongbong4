#include "Player.h"
static constexpr float DEFAULT_VISIBILITY = 8.0f;   // 기본 카메라 높이 느낌
static constexpr float DEFAULT_SPEED      = 1.0f;   // 기본 속도

Player::Player()
    : m_name("")
    , m_pos(0, 0)
    , m_defaultVisibility(DEFAULT_VISIBILITY)
    , m_defaultSpeed(DEFAULT_SPEED)
    , m_visibility(DEFAULT_VISIBILITY)
    , m_speed(DEFAULT_SPEED)
{
}

Player::Player(const std::string& name)
    : m_name(name)
    , m_pos(0, 0)
    , m_defaultVisibility(DEFAULT_VISIBILITY)
    , m_defaultSpeed(DEFAULT_SPEED)
    , m_visibility(DEFAULT_VISIBILITY)
    , m_speed(DEFAULT_SPEED)
{
}

void Player::setName(const std::string& name)
{
    m_name = name;
}

const std::string& Player::getName() const
{
    return m_name;
}

void Player::setGridPosition(int row, int col)
{
    m_pos.row = row;
    m_pos.col = col;
}

GridPos Player::getGridPosition() const
{
    return m_pos;
}

int Player::getRow() const
{
    return m_pos.row;
}

int Player::getCol() const
{
    return m_pos.col;
}

void Player::setVisibility(float v)
{
    m_visibility = v;
}

float Player::getVisibility() const
{
    return m_visibility;
}

void Player::setSpeed(float s)
{
    m_speed = s;
}

float Player::getSpeed() const
{
    return m_speed;
}

void Player::resetStatus()
{
    m_visibility = m_defaultVisibility;
    m_speed      = m_defaultSpeed;
}
