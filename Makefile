CXX := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -O2
SRC := src/main.cpp src/graph.cpp
BIN := metro_planner

.PHONY: all run clean

all: $(BIN)

$(BIN): $(SRC) src/graph.h
	$(CXX) $(CXXFLAGS) -o $(BIN) $(SRC)

run: $(BIN)
	./$(BIN)

clean:
	rm -f $(BIN)
