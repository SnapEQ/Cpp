#ifndef MAZE_H
#define MAZE_H

#include <QPainter>

const int TILE = 24;
const int MAZE_COLS = 21;
const int MAZE_ROWS = 21;

class Maze {
  public:
    Maze();

    void reset();
    bool isWall(int col, int row) const;
    char eat(int col, int row);
    int dotsLeft() const
    {
        return dots;
    }
    void draw(QPainter& painter) const;

  private:
    char cells[MAZE_ROWS][MAZE_COLS + 1];
    int dots;
};

#endif
