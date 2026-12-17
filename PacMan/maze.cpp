#include "maze.h"
#include <cstring>

static const char* LAYOUT[MAZE_ROWS] = {
    "#####################",
    "#.........#.........#",
    "#o###.###.#.###.###o#",
    "#...................#",
    "#.###.#.#####.#.###.#",
    "#.....#...#...#.....#",
    "#####.###.#.###.#####",
    "#####.#.......#.#####",
    "#####.#.##-##.#.#####",
    "     ...#   #...     ",
    "#####.#.#####.#.#####",
    "#####.#.......#.#####",
    "#####.#.#####.#.#####",
    "#.........#.........#",
    "#.###.###.#.###.###.#",
    "#o..#..... .....#..o#",
    "###.#.#.#####.#.#.###",
    "#.....#...#...#.....#",
    "#.#######.#.#######.#",
    "#...................#",
    "#####################",
};

Maze::Maze()
{
    reset();
}

void Maze::reset()
{
    dots = 0;
    for (int r = 0; r < MAZE_ROWS; r++) {
        strcpy(cells[r], LAYOUT[r]);
        for (int c = 0; c < MAZE_COLS; c++)
            if (cells[r][c] == '.' || cells[r][c] == 'o')
                dots++;
    }
}

bool Maze::isWall(int col, int row) const
{
    if (row < 0 || row >= MAZE_ROWS)
        return true;
    col = (col + MAZE_COLS) % MAZE_COLS;
    return cells[row][col] == '#' || cells[row][col] == '-';
}

char Maze::eat(int col, int row)
{
    char c = cells[row][col];
    if (c == '.' || c == 'o') {
        cells[row][col] = ' ';
        dots--;
        return c;
    }
    return ' ';
}

void Maze::draw(QPainter& painter) const
{
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(255, 200, 150));

    for (int r = 0; r < MAZE_ROWS; r++) {
        for (int c = 0; c < MAZE_COLS; c++) {
            int x = c * TILE;
            int y = r * TILE;
            QPoint center(x + TILE / 2, y + TILE / 2);

            switch (cells[r][c]) {
            case '#':
                painter.fillRect(x, y, TILE, TILE, QColor(30, 30, 160));
                break;
            case '-':
                painter.fillRect(x, y + TILE / 2 - 2, TILE, 4, Qt::magenta);
                break;
            case '.':
                painter.drawEllipse(center, 2, 2);
                break;
            case 'o':
                painter.drawEllipse(center, 6, 6);
                break;
            }
        }
    }
}
