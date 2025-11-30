# Makefile for Sudoku Solver

CXX = g++
CXXFLAGS = -std=c++17 -Wall -O2
TARGET = sudoku_solver
SOURCES = SudokuSolver.cpp main.cpp
OBJECTS = $(SOURCES:.cpp=.o)

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) -o $@ $^

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $<

clean:
	rm -f $(OBJECTS) $(TARGET)

run: $(TARGET)
	./$(TARGET)
