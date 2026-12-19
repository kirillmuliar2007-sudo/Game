#include "gamelogic.h"

extern "C" Q_DECL_EXPORT int getWinLine(const int* board, int* outLine)
{
    if (!board) return 0;

    const int lines[8][3] = {
        {0, 1, 2}, {3, 4, 5}, {6, 7, 8},
        {0, 3, 6}, {1, 4, 7}, {2, 5, 8},
        {0, 4, 8}, {2, 4, 6}
    };

    for (const auto& line : lines) {
        int a = board[line[0]];
        int b = board[line[1]];
        int c = board[line[2]];
        if (a != 0 && a == b && b == c) {
            if (outLine) {
                outLine[0] = line[0];
                outLine[1] = line[1];
                outLine[2] = line[2];
            }
            return a;
        }
    }
    return 0;
}

extern "C" Q_DECL_EXPORT int checkWinner(const int* board)
{
    if (!board) return 0;

    int win = getWinLine(board, nullptr);
    if (win != 0) return win;

    for (int i = 0; i < 9; ++i) {
        if (board[i] == 0) {
            return 0;
        }
    }

    return 3;
}
