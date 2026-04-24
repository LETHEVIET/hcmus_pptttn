CXX      = g++
CXXFLAGS = -O2 -std=c++17
LIBS     = -lmpfr -lgmp

TARGETS  = exp1_double_error exp2_newton_sqrt exp3_benchmark exp4_precision_table

.PHONY: all clean run plots figures

all: $(TARGETS)

exp1_double_error: exp1_double_error.cpp
	$(CXX) $(CXXFLAGS) $< $(LIBS) -o $@

exp2_newton_sqrt: exp2_newton_sqrt.cpp
	$(CXX) $(CXXFLAGS) $< $(LIBS) -o $@

exp3_benchmark: exp3_benchmark.cpp
	$(CXX) $(CXXFLAGS) $< $(LIBS) -o $@

exp4_precision_table: exp4_precision_table.cpp
	$(CXX) $(CXXFLAGS) $< $(LIBS) -o $@

# Run all experiments (produces results/*.csv as a side effect).
run: all
	@echo "\n====== Exp 1: Double accumulated error ======"
	./exp1_double_error
	@echo "\n====== Exp 2: Newton-Raphson sqrt ======"
	./exp2_newton_sqrt
	@echo "\n====== Exp 3: Performance benchmark ======"
	./exp3_benchmark
	@echo "\n====== Exp 4: Precision table ======"
	./exp4_precision_table

# Generate slide figures from the CSV files via Python (uv runs a
# PEP 723 inline-metadata script; dependencies resolved automatically).
figures plots: results/exp1_error.csv results/benchmark.csv results/newton.csv
	uv run plot.py

results/exp1_error.csv: exp1_double_error
	./exp1_double_error

results/benchmark.csv: exp3_benchmark
	./exp3_benchmark

results/newton.csv: exp2_newton_sqrt
	./exp2_newton_sqrt

# End-to-end: compile + run + plot.
reproduce: run figures

clean:
	rm -f $(TARGETS)
	rm -rf results
