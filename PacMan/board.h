#ifndef BOARD_H
#define BOARD_H

#include <QWidget>
#include <vector>
#include "creatures.h"
#include "maze.h"

class QTimer;

class Board : public QWidget {
    Q_OBJECT

  public:
    Board(QWidget* parent = 0);

  protected:
    void paintEvent(QPaintEvent* event);
    void keyPressEvent(QKeyEvent* event);

  private slots:
    void gameTick();

  private:
    enum State { Waiting, Playing, GameOver, Won };

    void newGame();
    void resetPositions();
    void steer(Direction d);
    bool playerCaught();

    Maze maze;
    Player player;
    std::vector<Ghost> ghosts;
    QTimer* timer;

    State state;
    int score;
    int lives;
    int tick;
};

#endif
