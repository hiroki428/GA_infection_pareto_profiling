# GA Pareto Optimization - Profiling Version Makefile
# 各GA処理の実行時間測定機能付きビルド

# Compiler settings
CXX_LOCAL = g++-15
CXX_SUPERCOMPUTER = icpc
CXXFLAGS_LOCAL = -fopenmp -O2 -std=c++20 -g -Wall -Wextra
CXXFLAGS_SUPERCOMPUTER = -qopenmp -O3 -std=c++20 -g

# Source directory
SRCDIR = src
SOURCES = $(SRCDIR)/source.cpp $(SRCDIR)/calculation.cpp $(SRCDIR)/globals.cpp \
          $(SRCDIR)/infection.cpp $(SRCDIR)/agent.cpp \
          $(SRCDIR)/random.cpp $(SRCDIR)/profiling.cpp

# Target executables
TARGET_LOCAL = ga_pareto_profiling
TARGET_SUPERCOMPUTER = ga_pareto_profiling_sc

# Result directory
RESULT_DIR = Result_profiling

# Default target
all: local

# Local build (for development and testing)
local: $(TARGET_LOCAL)

$(TARGET_LOCAL): $(SOURCES)
	@echo "Building for local environment with profiling..."
	$(CXX_LOCAL) $(CXXFLAGS_LOCAL) -o $@ $^
	@echo "Local build complete: $@"

# Supercomputer build
supercomputer: $(TARGET_SUPERCOMPUTER)

$(TARGET_SUPERCOMPUTER): $(SOURCES)
	@echo "Building for supercomputer environment with profiling..."
	$(CXX_SUPERCOMPUTER) $(CXXFLAGS_SUPERCOMPUTER) -o $@ $^
	@echo "Supercomputer build complete: $@"

# Alternative supercomputer build (if icpc not available)
build-supercomputer:
	@echo "Building for supercomputer with g++..."
	g++ -fopenmp -O3 -std=c++20 -g -o $(TARGET_SUPERCOMPUTER) $(SOURCES)

# Run with small parameters for testing
test-run: $(TARGET_LOCAL)
	@echo "Running profiling test with small parameters..."
	@mkdir -p $(RESULT_DIR)
	./$(TARGET_LOCAL)

# Run with production parameters
prod-run: $(TARGET_LOCAL)
	@echo "Running profiling with production parameters..."
	@echo "Note: Make sure to set large parameters in globals.cpp before running"
	@mkdir -p $(RESULT_DIR)
	./$(TARGET_LOCAL)

# Submit to supercomputer (example)
submit: $(TARGET_SUPERCOMPUTER)
	@echo "Submitting to supercomputer..."
	@echo "Please modify source_profiling.sh as needed and run:"
	@echo "qsub source_profiling.sh"

# Clean targets
clean:
	rm -f $(TARGET_LOCAL) $(TARGET_SUPERCOMPUTER)
	@echo "Cleaned executables"

clean-results:
	rm -rf $(RESULT_DIR)/*
	@echo "Cleaned result files"

clean-all: clean clean-results
	@echo "Cleaned everything"

# Create result directory
init:
	mkdir -p $(RESULT_DIR)
	@echo "Created result directory: $(RESULT_DIR)"

# Help
help:
	@echo "Available targets:"
	@echo "  all           - Build for local environment (default)"
	@echo "  local         - Build for local environment with g++-15"
	@echo "  supercomputer - Build for supercomputer with icpc"
	@echo "  build-supercomputer - Alternative supercomputer build with g++"
	@echo "  test-run      - Run with small test parameters"
	@echo "  prod-run      - Run with production parameters"
	@echo "  submit        - Prepare for supercomputer submission"
	@echo "  clean         - Remove executables"
	@echo "  clean-results - Remove result files"
	@echo "  clean-all     - Remove everything"
	@echo "  init          - Create result directory"
	@echo "  help          - Show this help"
	@echo ""
	@echo "Before running:"
	@echo "1. Edit globals.cpp to set appropriate parameters"
	@echo "2. For production: set large maxGeneration, populationSize"
	@echo "3. For testing: set small maxGeneration (e.g., 5), populationSize (e.g., 20)"

.PHONY: all local supercomputer build-supercomputer test-run prod-run submit clean clean-results clean-all init help
