#pragma once
// MazeTypes.h
#pragma once
#include <vector>

// �� ĭ(Cell)�� ����: �� ���� �� + �߰� Ÿ��
// type: 0=�Ϲ� �ٴ�, 2=�ӵ� ������, 3=goal, 4=�þ� ������ ...
struct MazeCell {
  bool wallUp;
  bool wallDown;
  bool wallLeft;
  bool wallRight;
  int type;

  MazeCell()
      : wallUp(true),
        wallDown(true),
        wallLeft(true),
        wallRight(true),
        type(0) {}
};

enum class Direction { Up, Down, Left, Right };

// ������ Ŭ���̾�Ʈ���� ������ "���� ����" ������
struct ServerSnapshot {
  std::vector<std::vector<MazeCell>> cells;
  int myRow = 0;
  int myCol = 0;
  int otherRow = 0;
  int otherCol = 0;
};
