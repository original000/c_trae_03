#include "SudokuSolver.h"
#include <iostream>
#include <limits>

using namespace std;

// 读取一行9个数字，处理输入错误
bool readRow(int row, int board[9][9]) {
    cout << "请输入第" << row + 1 << "行（9个数字，空格分隔，0表示空）：";
    for (int i = 0; i < 9; ++i) {
        if (!(cin >> board[row][i])) {
            // 输入错误，清除输入缓冲区
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "输入错误，请重新输入该行！" << endl;
            return false;
        }
        // 检查数字是否在0-9范围内
        if (board[row][i] < 0 || board[row][i] > 9) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "数字必须在0-9之间，请重新输入该行！" << endl;
            return false;
        }
    }
    // 忽略该行剩余的输入
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    return true;
}

int main() {
    char continueChoice;

    do {
        int board[9][9];
        SudokuSolver solver;

        // 读取9行输入
        for (int i = 0; i < 9; ++i) {
            while (!readRow(i, board)) {
                // 重复读取直到正确
            }
        }

        // 设置棋盘并统计解的个数
        solver.setBoard(board);
        int solutionCount = solver.countSolutions();

        // 根据解的个数输出结果
        if (solutionCount == 0) {
            cout << "该数独无解！" << endl;
        } else if (solutionCount == 1) {
            cout << "该数独的唯一解为：" << endl;
            // 重新求解并打印
            solver.setBoard(board);
            solver.solveSudoku();
            solver.printBoard();
        } else {
            cout << "该数独有多解，共有" << solutionCount << "个解！" << endl;
        }

        // 询问是否继续
        cout << "是否继续输入下一题？(y/n)：";
        cin >> continueChoice;
        // 忽略输入缓冲区中的换行符
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

    } while (continueChoice == 'y' || continueChoice == 'Y');

    cout << "感谢使用数独求解器！" << endl;
    return 0;
}
