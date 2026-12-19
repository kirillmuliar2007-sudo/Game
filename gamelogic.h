#ifndef GAMELOGIC_H
#define GAMELOGIC_H

#include <QtCore/qglobal.h>

// 0 - игра идёт, 1 - победа X, 2 - победа O, 3 - ничья
extern "C" Q_DECL_EXPORT int checkWinner(const int* board);

// Записывает в outLine[3] индексы 3 победных клеток и возвращает 1 или 2 (иначе 0)
extern "C" Q_DECL_EXPORT int getWinLine(const int* board, int* outLine);

#endif // GAMELOGIC_H
