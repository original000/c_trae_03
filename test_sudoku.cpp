#include "SudokuSolver.h"
#include <iostream>

using namespace std;

// 测试案例1：唯一解的经典数独
int testCase1[9][9] = {
    {5, 3, 0, 0, 7, 0, 0, 0, 0},
    {6, 0, 0, 1, 9, 5, 0, 0, 0},
    {0, 9, 8, 0, 0, 0, 0, 6, 0},
    {8, 0, 0, 0, 6, 0, 0, 0, 3},
    {4, 0, 0, 8, 0, 3, 0, 0, 1},
    {7, 0, 0, 0, 2, 0, 0, 0, 6},
    {0, 6, 0, 0, 0, 0, 2, 8, 0},
    {0, 0, 0, 4, 1, 9, 0, 0, 5},
    {0, 0, 0, 0, 8, 0, 0, 7, 9}
};

// 测试案例2：无解的数独
int testCase2[9][9] = {
    {5, 3, 0, 0, 7, 0, 0, 0, 0},
    {6, 0, 0, 1, 9, 5, 0, 0, 0},
    {0, 9, 8, 0, 0, 0, 0, 6, 0},
    {8, 0, 0, 0, 6, 0, 0, 0, 3},
    {4, 0, 0, 8, 0, 3, 0, 0, 1},
    {7, 0, 0, 0, 2, 0, 0, 0, 6},
    {0, 6, 0, 0, 0, 0, 2, 8, 0},
    {0, 0, 0, 4, 1, 9, 0, 0, 5},
    {0, 0, 0, 0, 8, 0, 0, 7, 5} // 最后一行最后一个数字改为5，与第五行最后一个数字1冲突？不，这里是与第一列的5冲突
};

// 测试案例3：多解的数独（两个解）
int testCase3[9][9] = {
    {5, 3, 0, 0, 7, 0, 0, 0, 0},
    {6, 0, 0, 1, 9, 5, 0, 0, 0},
    {0, 9, 8, 0, 0, 0, 0, 6, 0},
    {8, 0, 0, 0, 6, 0, 0, 0, 3},
    {4, 0, 0, 8, 0, 3, 0, 0, 1},
    {7, 0, 0, 0, 2, 0, 0, 0, 6},
    {0, 6, 0, 0, 0, 0, 2, 8, 0},
    {0, 0, 0, 4, 1, 9, 0, 0, 5},
    {0, 0, 0, 0, 8, 0, 0, 0, 9} // 最后一行倒数第二个数字改为0，导致多解
};

int main() {
    SudokuSolver solver;
    int solutionCount;

    cout << "=== 测试案例1：唯一解的经典数独 ===" << endl;
    solver.setBoard(testCase1);
    cout << "原始数独：" << endl;
    solver.printBoard();
    solutionCount = solver.countSolutions();
    cout << "解的个数：" << solutionCount << endl;
    if (solutionCount == 1) {
        solver.setBoard(testCase1);
        solver.solveSudoku();
        cout << "解：" << endl;
        solver.printBoard();
    }
    cout << endl;

    cout << "=== 测试案例2：无解的数独 ===" << endl;
    solver.setBoard(testCase2);
    cout << "原始数独：" << endl;
    solver.printBoard();
    solutionCount = solver.countSolutions();
    cout << "解的个数：" << solutionCount << endl;
    cout << endl;

    cout << "=== 测试案例3：多解的数独 ===" << endl;
    solver.setBoard(testCase3);
    cout << "原始数独：" << endl;
    solver.printBoard();
    solutionCount = solver.countSolutions();
    cout << "解的个数：" << solutionCount << endl;
    cout << endl;

    cout << "=== 测试完成 ===" << endl;
    return 0;
}
