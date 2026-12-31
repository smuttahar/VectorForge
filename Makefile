CXX = g++
CXXFLAGS = -std=c++17 -O3 -Wall -Wextra -Iinclude -march=native -pthread
LIB_SRC = src/metrics.cpp src/vector_store.cpp src/topk.cpp src/brute_force.cpp src/text_io.cpp src/datagen.cpp src/kmeans.cpp src/ivf.cpp src/eval.cpp src/index_io.cpp
 
vectorforge.exe: src/main.cpp $(LIB_SRC)
	$(CXX) $(CXXFLAGS) src/main.cpp $(LIB_SRC) -o $@

test_metrics.exe: tests/test_metrics.cpp $(LIB_SRC)
	$(CXX) $(CXXFLAGS) tests/test_metrics.cpp $(LIB_SRC) -o $@

test_store_topk.exe: tests/test_store_topk.cpp $(LIB_SRC)
	$(CXX) $(CXXFLAGS) tests/test_store_topk.cpp $(LIB_SRC) -o $@

test_brute_force.exe: tests/test_brute_force.cpp $(LIB_SRC)
	$(CXX) $(CXXFLAGS) tests/test_brute_force.cpp $(LIB_SRC) -o $@

test_bulk_io.exe: tests/test_bulk_io.cpp $(LIB_SRC)
	$(CXX) $(CXXFLAGS) tests/test_bulk_io.cpp $(LIB_SRC) -o $@

test_datagen.exe: tests/test_datagen.cpp $(LIB_SRC)
	$(CXX) $(CXXFLAGS) tests/test_datagen.cpp $(LIB_SRC) -o $@

test_kmeans.exe: tests/test_kmeans.cpp $(LIB_SRC)
	$(CXX) $(CXXFLAGS) tests/test_kmeans.cpp $(LIB_SRC) -o $@

test_ivf.exe: tests/test_ivf.cpp $(LIB_SRC)
	$(CXX) $(CXXFLAGS) tests/test_ivf.cpp $(LIB_SRC) -o $@

test_eval.exe: tests/test_eval.cpp $(LIB_SRC)
	$(CXX) $(CXXFLAGS) tests/test_eval.cpp $(LIB_SRC) -o $@

eval_ivf.exe: bench/eval_ivf.cpp $(LIB_SRC)
	$(CXX) $(CXXFLAGS) bench/eval_ivf.cpp $(LIB_SRC) -o $@

test_index_io.exe: tests/test_index_io.cpp $(LIB_SRC)
	$(CXX) $(CXXFLAGS) tests/test_index_io.cpp $(LIB_SRC) -o $@

bench.exe: bench/bench.cpp $(LIB_SRC)
	$(CXX) $(CXXFLAGS) bench/bench.cpp $(LIB_SRC) -o $@

sift_bench.exe: bench/sift.cpp $(LIB_SRC)
	$(CXX) $(CXXFLAGS) bench/sift.cpp $(LIB_SRC) -o $@

test_parallel.exe: tests/test_parallel.cpp $(LIB_SRC)
	$(CXX) $(CXXFLAGS) tests/test_parallel.cpp $(LIB_SRC) -o $@

threads_bench.exe: bench/threads.cpp $(LIB_SRC)
	$(CXX) $(CXXFLAGS) bench/threads.cpp $(LIB_SRC) -o $@