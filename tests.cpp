#include <QtTest>
#include "gamelogic.h"

class GameLogicTests : public QObject
{
    Q_OBJECT

private slots:
    void testCrossWinRow()
    {
        int board[9] = {
            1, 1, 1,
            2, 2, 0,
            0, 0, 0
        };
        QCOMPARE(checkWinner(board), 1);
    }

    void testNoughtWinDiagonal()
    {
        int board[9] = {
            2, 1, 1,
            1, 2, 0,
            0, 0, 2
        };
        QCOMPARE(checkWinner(board), 2);
    }

    void testDraw()
    {
        int board[9] = {
            1, 2, 1,
            1, 2, 2,
            2, 1, 1
        };
        QCOMPARE(checkWinner(board), 3);
    }

    void testGameInProgress()
    {
        int board[9] = {
            1, 0, 2,
            0, 1, 0,
            0, 0, 0
        };
        QCOMPARE(checkWinner(board), 0);
    }
};

QTEST_MAIN(GameLogicTests)
#include "tests.moc"
