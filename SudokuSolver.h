#ifndef SUDOKUSOLVER_H
#define SUDOKUSOLVER_H

class SudokuSolver {
private:
    int board[9][9];
    int solutionCount;

    bool isSafe(int row, int col, int num);
    void solveBacktrack(int row, int col);

public:
    SudokuSolver();
    void setBoard(int inputBoard[9][9]);
    void printBoard();
    bool solveSudoku();
    int countSolutions();
};

#endif // SUDOKUSOLVER_H
