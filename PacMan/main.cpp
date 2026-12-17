#include <QApplication>
#include <cstdlib>
#include <ctime>

#include "board.h"

int main(int argc, char* argv[])
{
    srand(time(0));

    QApplication app(argc, argv);
    Board board;
    board.setWindowTitle("Maze Chase");
    board.show();
    return app.exec();
}
