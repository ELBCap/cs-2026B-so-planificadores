CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -g -Iinclude

planificador: src/*.cpp include/*.h
	$(CXX) $(CXXFLAGS) src/*.cpp -o planificador

clean:
	rm -f planificador
