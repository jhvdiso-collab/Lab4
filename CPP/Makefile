CXX ?= g++
CXXFLAGS ?= -O2 -Wall -Wextra -pedantic
THREADS = -pthread
.PHONY: all task1 task2 task3 clean
all: task1 task2 task3
task1:
	$(CXX) -std=c++20 $(CXXFLAGS) $(THREADS) task1/main.cpp task1/locks.cpp task1/benchmark.cpp -o task1/code
task2:
	$(CXX) -std=c++17 $(CXXFLAGS) $(THREADS) task2/main.cpp task2/stores.cpp -o task2/code
task3:
	$(CXX) -std=c++20 $(CXXFLAGS) $(THREADS) task3/main.cpp task3/rw_lock.cpp task3/scenario.cpp -o task3/code
clean:
	rm -f task1/code task2/code task3/code
