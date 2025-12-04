#pragma once
#ifndef BOARD_H
#define BOARD_H

#include <vector>
#include <glad/glad.h>
#include "MazeTypes.h"

class Board {
private:
    std::vector<std::vector<MazeCell>> m_cells;
    float m_tileSize;

    void drawCube(float x, float y, float z, float w, float h, float d) const;

public:
    Board();

    void setCells(const std::vector<std::vector<MazeCell>>& cells,
                  float tileSize = 1.0f);

    void draw() const;

};

#endif
