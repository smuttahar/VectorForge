CXX = g++
CXXFLAGS = -std=c++17 -O3 -Wall -Wextra -Iinclude
SRC = $(wildcard src/*.cpp)

vectorforge.exe: $(SRC)
	$(CXX) $(CXXFLAGS) $(SRC) -o $@