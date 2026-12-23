
CXX = g++
CXXFLAGS = -O2 -std=c++17 -Wall
OMP = -fopenmp
MPI = -lmsmpi

.PHONY: all tests clean

all: serial_proto batch_omp mpi_batch tests

serial_proto: src/main.cpp src/serial.cpp src/maze_gen.cpp src/bfs_omp.cpp
	$(CXX) $(CXXFLAGS) $(OMP) $^ -o serial_proto

batch_omp: src/batch_omp.cpp src/serial.cpp src/maze_gen.cpp
	$(CXX) $(CXXFLAGS) $(OMP) $^ -o batch_omp

mpi_batch: src/mpi_batch.cpp src/serial.cpp src/maze_gen.cpp
	$(CXX) $(CXXFLAGS) $(OMP) $^ $(MPI) -o mpi_batch

tests: tests/test_correctness.cpp src/serial.cpp src/maze_gen.cpp src/bfs_omp.cpp
	$(CXX) $(CXXFLAGS) $(OMP) $^ -o tests/test_correctness

clean:
	rm -f serial_proto batch_omp mpi_batch tests/test_correctness *.exe