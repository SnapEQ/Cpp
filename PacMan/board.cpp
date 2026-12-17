#include <QKeyEvent>
#include <QPainter>
#include <QTimer>

#include "board.h"

static const int TICK_MS = 150;
static const int HUD_HEIGHT = 30;
static const int START_LIVES = 3;
static const int SCARED_TICKS = 50;

Board::Board(QWidget* parent) : QWidget(parent), player(10, 15)
{
    ghosts.push_back(Ghost(10, 7, Qt::red, 8, 0));
    ghosts.push_back(Ghost(9, 9, Qt::green, 6, 15));
    ghosts.push_back(Ghost(10, 9, Qt::cyan, 4, 40));
    ghosts.push_back(Ghost(11, 9, QColor(255, 160, 0), 2, 70));

    setFixedSize(MAZE_COLS * TILE, MAZE_ROWS * TILE + HUD_HEIGHT);
    setFocusPolicy(Qt::StrongFocus);

    timer = new QTimer(this);
    connect(timer, SIGNAL(timeout()), this, SLOT(gameTick()));
    timer->start(TICK_MS);

    newGame();
}

void Board::newGame()
{
    maze.reset();
    score = 0;
    lives = START_LIVES;
    resetPositions();
}

void Board::resetPositions()
{
    player.reset();
    for (size_t i = 0; i < ghosts.size(); i++)
        ghosts[i].reset();
    tick = 0;
    state = Waiting;
    update();
}

void Board::gameTick()
{
    if (state != Playing)
        return;
    tick++;

    player.move(maze);
    char food = maze.eat(player.col(), player.row());
    if (food == '.') {
        score += 10;
    }
    else if (food == 'o') {
        score += 50;
        for (size_t i = 0; i < ghosts.size(); i++)
            ghosts[i].scare(SCARED_TICKS);
    }

    if (maze.dotsLeft() == 0) {
        state = Won;
    }
    else if (!playerCaught()) {
        for (size_t i = 0; i < ghosts.size(); i++)
            ghosts[i].update(maze, player, tick);
        playerCaught();
    }
    update();
}

bool Board::playerCaught()
{
    for (size_t i = 0; i < ghosts.size(); i++) {
        Ghost& g = ghosts[i];
        if (g.isHome() || g.col() != player.col() || g.row() != player.row())
            continue;

        if (g.isScared()) {
            score += 200;
            g.eaten();
        }
        else {
            lives--;
            if (lives == 0)
                state = GameOver;
            else
                resetPositions();
            return true;
        }
    }
    return false;
}

void Board::steer(Direction d)
{
    player.setWish(d);
    if (state == Waiting)
        state = Playing;
}

void Board::keyPressEvent(QKeyEvent* event)
{
    switch (event->key()) {
    case Qt::Key_Up:
        steer(Up);
        break;
    case Qt::Key_Down:
        steer(Down);
        break;
    case Qt::Key_Left:
        steer(Left);
        break;
    case Qt::Key_Right:
        steer(Right);
        break;
    case Qt::Key_Space:
        if (state == GameOver || state == Won)
            newGame();
        break;
    case Qt::Key_Escape:
        close();
        break;
    default:
        QWidget::keyPressEvent(event);
    }
}

void Board::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), Qt::black);

    maze.draw(painter);
    if (state != GameOver) {
        for (size_t i = 0; i < ghosts.size(); i++)
            ghosts[i].draw(painter);
        player.draw(painter);
    }

    int top = MAZE_ROWS * TILE;
    painter.setPen(Qt::white);
    painter.setFont(QFont("Arial", 14, QFont::Bold));
    painter.drawText(QRect(10, top, 200, HUD_HEIGHT), Qt::AlignVCenter | Qt::AlignLeft,
                     QString("SCORE: %1").arg(score));

    painter.setPen(Qt::NoPen);
    painter.setBrush(Qt::yellow);
    for (int i = 0; i < lives; i++)
        painter.drawEllipse(width() - 25 - i * 22, top + 8, 14, 14);

    QString message;
    if (state == Waiting)
        message = "Press an arrow key";
    else if (state == GameOver)
        message = "GAME OVER - press Space";
    else if (state == Won)
        message = "YOU WIN! - press Space";

    if (!message.isEmpty()) {
        painter.setPen(Qt::yellow);
        painter.drawText(QRect(0, 11 * TILE, width(), TILE), Qt::AlignCenter, message);
    }
}
