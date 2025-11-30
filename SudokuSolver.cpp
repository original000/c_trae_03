#include "SudokuSolver.h"
#include <iostream>
#include <iomanip>

using namespace std;

SudokuSolver::SudokuSolver() {
    // 初始化棋盘为全0
    for (int i = 0; i < 9; ++i) {
        for (int j = 0; j < 9; ++j) {
            board[i][j] = 0;
        }
    }
    solutionCount = 0;
}

void SudokuSolver::setBoard(int inputBoard[9][9]) {
    for (int i = 0; i < 9; ++i) {
        for (int j = 0; j < 9; ++j) {
            board[i][j] = inputBoard[i][j];
        }
    }
}

void SudokuSolver::printBoard() {
    cout << "+-------+-------+-------+" << endl;
    for (int i = 0; i < 9; ++i) {
        cout << "| ";
        for (int j = 0; j < 9; ++j) {
            if (board[i][j] == 0) {
                cout << ". ";
            } else {
                cout << board[i][j] << " ";
            }
            if ((j + 1) % 3 == 0) {
                cout << "| ";
            }
        }
        cout << endl;
        if ((i + 1) % 3 == 0) {
            cout << "+-------+-------+-------+" << endl;
        }
    }
}

bool SudokuSolver::isSafe(int row, int col, int num) {
    // 检查行
    for (int x = 0; x < 9; ++x) {
        if (board[row][x] == num) {
            return false;
        }
    }

    // 检查列
    for (int x = 0; x < 9; ++x) {
        if (board[x][col] == num) {
            return false;
        }
    }

    // 检查3x3宫格
    int startRow = row - row % 3;
    int startCol = col - col % 3;
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            if (board[i + startRow][j + startCol] == num) {
                return false;
            }
        }
    }

    return true;
}

void SudokuSolver::solveBacktrack(int row, int col) {
    // 到达最后一个单元格的下一个位置，找到一个解
    if (row == 9) {
        solutionCount++;
        return;
    }

    // 找到下一个空单元格
    int nextRow, nextCol;
    if (col == 8) {
        nextRow = row + 1;
        nextCol = 0;
    } else {
        nextRow = row;
        nextCol = col + 1;
    }

    // 当前单元格已经有数字，直接处理下一个
    if (board[row][col] != 0) {
        solveBacktrack(nextRow, nextCol);
    } else {
        // 尝试所有可能的数字
        for (int num = 1; num <= 9; ++num) {
            if (isSafe(row, col, num)) {
                board[row][col] = num;
                solveBacktrack(nextRow, nextCol);
                board[row][col] = 0; // 回溯

                // 如果已经找到两个解，提前返回以提高效率
                if (solutionCount >= 2) {
                    return;
                }
            }
        }
    }
}

bool SudokuSolver::solveSudoku() {
    int row = 0, col = 0;
    bool foundEmpty = false;

    // 找到第一个空单元格
    for (int i = 0; i < 9 && !foundEmpty; ++i) {
        for (int j = 0; j < 9 && !foundEmpty; ++j) {
            if (board[i][j] == 0) {
                row = i;
                col = j;
                foundEmpty = true;
            }
        }
    }

    // 如果没有空单元格，数独已经解决
    if (!foundEmpty) {
        return true;
    }

    // 尝试所有可能的数字
    for (int num = 1; num <= 9; ++num) {
        if (isSafe(row, col, num)) {
            board[row][col] = num;

            if (solveSudoku()) {
                return true;
            }

            board[row][col] = 0; // 回溯
        }
    }

    return false; // 无解
}

int SudokuSolver::countSolutions() {
    solutionCount = 0;
    solveBacktrack(0, 0);
    return solutionCount;
}
