#include "creatures.h"
#include <cstdlib>

static const int EXIT_COL = 10;
static const int EXIT_ROW = 7;
static const int HOUSE_COL = 10;
static const int HOUSE_ROW = 9;
static const int RESPAWN_TICKS = 30;

int dx(Direction d)
{
    if (d == Left)
        return -1;
    if (d == Right)
        return 1;
    return 0;
}

int dy(Direction d)
{
    if (d == Up)
        return -1;
    if (d == Down)
        return 1;
    return 0;
}

Direction opposite(Direction d)
{
    switch (d) {
    case Up:
        return Down;
    case Down:
        return Up;
    case Left:
        return Right;
    case Right:
        return Left;
    default:
        return Stop;
    }
}

Creature::Creature(int col, int row) : x(col), y(row), dir(Stop), startX(col), startY(row)
{
}

void Creature::reset()
{
    x = startX;
    y = startY;
    dir = Stop;
}

bool Creature::canGo(const Maze& maze, Direction d) const
{
    return d != Stop && !maze.isWall(x + dx(d), y + dy(d));
}

void Creature::step()
{
    x = (x + dx(dir) + MAZE_COLS) % MAZE_COLS;
    y = y + dy(dir);
}

QRect Creature::cellRect() const
{
    return QRect(x * TILE, y * TILE, TILE, TILE);
}

Player::Player(int col, int row) : Creature(col, row), wish(Stop), facing(Left), mouthOpen(true)
{
}

void Player::reset()
{
    Creature::reset();
    wish = Stop;
    facing = Left;
    mouthOpen = true;
}

void Player::move(const Maze& maze)
{
    if (canGo(maze, wish))
        dir = wish;
    if (!canGo(maze, dir)) {
        dir = Stop;
        return;
    }
    step();
    facing = dir;
    mouthOpen = !mouthOpen;
}

void Player::draw(QPainter& painter) const
{
    int angle = 0;
    switch (facing) {
    case Right:
        angle = 0;
        break;
    case Up:
        angle = 90;
        break;
    case Left:
        angle = 180;
        break;
    case Down:
        angle = 270;
        break;
    default:
        break;
    }
    int mouth = mouthOpen ? 40 : 5;

    painter.setPen(Qt::NoPen);
    painter.setBrush(Qt::yellow);
    painter.drawPie(cellRect().adjusted(2, 2, -2, -2), (angle + mouth) * 16, (360 - 2 * mouth) * 16);
}

Ghost::Ghost(int col, int row, QColor color, int smartness, int delay)
    : Creature(col, row), color(color), smartness(smartness), delay(delay), homeTicks(delay),
      scaredTicks(0)
{
}

void Ghost::reset()
{
    Creature::reset();
    homeTicks = delay;
    scaredTicks = 0;
}

void Ghost::scare(int ticks)
{
    if (isHome())
        return;
    scaredTicks = ticks;
    dir = opposite(dir);
}

void Ghost::eaten()
{
    x = HOUSE_COL;
    y = HOUSE_ROW;
    dir = Stop;
    homeTicks = RESPAWN_TICKS;
    scaredTicks = 0;
}

void Ghost::update(const Maze& maze, const Player& player, int tick)
{
    if (homeTicks > 0) {
        homeTicks--;
        if (homeTicks == 0) {
            x = EXIT_COL;
            y = EXIT_ROW;
            dir = Left;
        }
        return;
    }

    if (scaredTicks > 0) {
        scaredTicks--;
        if (tick % 2 == 0)
            return;
    }
    else if (tick % 5 == 0) {
        return;
    }

    dir = chooseDirection(maze, player);
    step();
}

Direction Ghost::chooseDirection(const Maze& maze, const Player& player) const
{
    const Direction all[4] = {Up, Left, Down, Right};

    Direction options[4];
    int count = 0;
    for (int i = 0; i < 4; i++)
        if (all[i] != opposite(dir) && canGo(maze, all[i]))
            options[count++] = all[i];
    if (count == 0)
        return opposite(dir);

    if (isScared() || rand() % 10 >= smartness)
        return options[rand() % count];

    Direction best = options[0];
    int bestDist = -1;
    for (int i = 0; i < count; i++) {
        int ddx = x + dx(options[i]) - player.col();
        int ddy = y + dy(options[i]) - player.row();
        int dist = ddx * ddx + ddy * ddy;
        if (bestDist < 0 || dist < bestDist) {
            bestDist = dist;
            best = options[i];
        }
    }
    return best;
}

void Ghost::draw(QPainter& painter) const
{
    QColor body = color;
    if (isScared())
        body = (scaredTicks < 15 && scaredTicks % 2 == 0) ? Qt::white : Qt::blue;

    QRect r = cellRect().adjusted(2, 2, -2, -2);
    QPoint c = r.center();

    painter.setPen(Qt::NoPen);
    painter.setBrush(body);
    painter.drawEllipse(r);
    painter.drawRect(r.left(), c.y(), r.width(), r.height() / 2);

    painter.setBrush(Qt::white);
    painter.drawEllipse(QPoint(c.x() - 4, c.y() - 2), 3, 3);
    painter.drawEllipse(QPoint(c.x() + 4, c.y() - 2), 3, 3);
}
