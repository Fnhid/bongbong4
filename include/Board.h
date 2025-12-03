#pragma once
#ifndef BOARD_H
#define BOARD_H
#include <vector>
#include <glad/glad.h>

#include "MazeTypes.h"

class Board {
public:
    Board();

    void setCells(const std::vector<std::vector<MazeCell>>& cells,
                  float tileSize = 1.0f);

    void draw() const;

    int rows() const {return m_rows;}
    int cols() const {return m_cols;}
    float tileSize() const { return m_tileSize; }

    const MazeCell& cellAt(int r, int c) const;

private:
    std::vector<std::vector<MazeCell>> m_cells;
    float m_tileSize;

    void drawCell(int row, int col, const MazeCell& cell) const;

    int m_rows;
    int m_cols;
};

#endif