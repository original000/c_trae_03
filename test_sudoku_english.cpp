#include "SudokuSolver.h"
#include <iostream>

using namespace std;

// Test Case 1: Classic Sudoku with unique solution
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

// Test Case 2: Sudoku with no solution
int testCase2[9][9] = {
    {5, 3, 0, 0, 7, 0, 0, 0, 0},
    {6, 0, 0, 1, 9, 5, 0, 0, 0},
    {0, 9, 8, 0, 0, 0, 0, 6, 0},
    {8, 0, 0, 0, 6, 0, 0, 0, 3},
    {4, 0, 0, 8, 0, 3, 0, 0, 1},
    {7, 0, 0, 0, 2, 0, 0, 0, 6},
    {0, 6, 0, 0, 0, 0, 2, 8, 0},
    {0, 0, 0, 4, 1, 9, 0, 0, 5},
    {0, 0, 0, 0, 8, 0, 0, 7, 5} // Conflict in last row, last column (5 already exists in first column)
};

// Test Case 3: Sudoku with multiple solutions (at least 2)
int testCase3[9][9] = {
    {5, 3, 0, 0, 7, 0, 0, 0, 0},
    {6, 0, 0, 1, 9, 5, 0, 0, 0},
    {0, 9, 8, 0, 0, 0, 0, 6, 0},
    {8, 0, 0, 0, 6, 0, 0, 0, 3},
    {4, 0, 0, 8, 0, 3, 0, 0, 1},
    {7, 0, 0, 0, 2, 0, 0, 0, 6},
    {0, 6, 0, 0, 0, 0, 2, 8, 0},
    {0, 0, 0, 4, 1, 9, 0, 0, 5},
    {0, 0, 0, 0, 8, 0, 0, 0, 9} // Removed a number to create multiple solutions
};

// Test Case 4: Already solved Sudoku
int testCase4[9][9] = {
    {5, 3, 4, 6, 7, 8, 9, 1, 2},
    {6, 7, 2, 1, 9, 5, 3, 4, 8},
    {1, 9, 8, 3, 4, 2, 5, 6, 7},
    {8, 5, 9, 7, 6, 1, 4, 2, 3},
    {4, 2, 6, 8, 5, 3, 7, 9, 1},
    {7, 1, 3, 9, 2, 4, 8, 5, 6},
    {9, 6, 1, 5, 3, 7, 2, 8, 4},
    {2, 8, 7, 4, 1, 9, 6, 3, 5},
    {3, 4, 5, 2, 8, 6, 1, 7, 9}
};

// Test Case 5: Empty Sudoku (many solutions)
int testCase5[9][9] = {
    {0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0}
};

void testSudoku(int testCase[9][9], const string& testName, int expectedSolutions) {
    SudokuSolver solver;
    solver.setBoard(testCase);
    
    cout << "=== Testing: " << testName << " ===" << endl;
    cout << "Original board:" << endl;
    solver.printBoard();
    
    int actualSolutions = solver.countSolutions();
    cout << "Expected solutions: " << expectedSolutions << endl;
    cout << "Actual solutions: " << actualSolutions << endl;
    
    if (actualSolutions == expectedSolutions) {
        cout << "✓ PASS" << endl;
        
        if (actualSolutions == 1) {
            solver.setBoard(testCase);
            solver.solveSudoku();
            cout << "Solution:" << endl;
            solver.printBoard();
        }
    } else {
        cout << "✗ FAIL" << endl;
    }
    
    cout << endl;
}

int main() {
    cout << "Sudoku Solver Test Suite" << endl;
    cout << "======================" << endl << endl;
    
    testSudoku(testCase1, "Classic Sudoku with unique solution", 1);
    testSudoku(testCase2, "Sudoku with no solution", 0);
    testSudoku(testCase3, "Sudoku with multiple solutions", 2); // At least 2
    testSudoku(testCase4, "Already solved Sudoku", 1);
    testSudoku(testCase5, "Empty Sudoku", -1); // Expected to have many solutions
    
    cout << "======================" << endl;
    cout << "Test Suite Complete" << endl;
    
    return 0;
}
