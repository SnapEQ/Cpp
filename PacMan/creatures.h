#ifndef CREATURES_H
#define CREATURES_H

#include <QColor>
#include <QPainter>
#include "maze.h"

enum Direction { Stop, Up, Down, Left, Right };

int dx(Direction d);
int dy(Direction d);
Direction opposite(Direction d);

class Creature {
  public:
    Creature(int col, int row);
    virtual ~Creature() {}

    virtual void reset();
    virtual void draw(QPainter& painter) const = 0;

    int col() const
    {
        return x;
    }
    int row() const
    {
        return y;
    }

  protected:
    bool canGo(const Maze& maze, Direction d) const;
    void step();
    QRect cellRect() const;

    int x, y;
    Direction dir;

  private:
    int startX, startY;
};

class Player : public Creature {
  public:
    Player(int col, int row);

    void reset();
    void draw(QPainter& painter) const;

    void setWish(Direction d)
    {
        wish = d;
    }
    void move(const Maze& maze);

  private:
    Direction wish;
    Direction facing;
    bool mouthOpen;
};

class Ghost : public Creature {
  public:
    Ghost(int col, int row, QColor color, int smartness, int delay);

    void reset();
    void draw(QPainter& painter) const;

    void update(const Maze& maze, const Player& player, int tick);
    void scare(int ticks);
    void eaten();

    bool isScared() const
    {
        return scaredTicks > 0;
    }
    bool isHome() const
    {
        return homeTicks > 0;
    }

  private:
    Direction chooseDirection(const Maze& maze, const Player& player) const;

    QColor color;
    int smartness;
    int delay;
    int homeTicks;
    int scaredTicks;
};

#endif
