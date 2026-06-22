# Makefile for Network Generator
CXX = g++-15
CXXFLAGS = -std=c++20 -O2 -Wall -Wextra -g

# ソースファイル
SOURCES = generate_networks.cpp ../src/smallworld.cpp ../src/random.cpp
TARGET = generate_networks

# オブジェクトファイル
OBJECTS = $(SOURCES:.cpp=.o)

# デフォルトターゲット
all: $(TARGET)

# 実行ファイルの生成
$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJECTS)

# オブジェクトファイルの生成
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

# クリーンアップ
clean:
	rm -f $(OBJECTS) $(TARGET)
	rm -rf networks/

# ネットワーク生成実行
generate: $(TARGET)
	./$(TARGET)

# ネットワークファイルの確認
check:
	@echo "Checking generated networks..."
	@if [ -d "networks" ]; then \
		echo "Networks directory exists"; \
		echo "Number of network files: $$(ls networks/network_*.bin 2>/dev/null | wc -l)"; \
		echo "Statistics file: $$(ls networks/network_statistics.csv 2>/dev/null || echo 'Not found')"; \
		echo "Total directory size: $$(du -sh networks 2>/dev/null || echo 'Unknown')"; \
		echo "Sample file sizes:"; \
		ls -lh networks/network_000*.bin 2>/dev/null | head -3 || echo "No binary files found"; \
	else \
		echo "Networks directory does not exist"; \
	fi

# テストローダー
test: test_loader.cpp network_loader.hpp
	$(CXX) $(CXXFLAGS) -o test_loader test_loader.cpp
	./test_loader

# ヘルプ
help:
	@echo "Available targets:"
	@echo "  all       - Build the network generator"
	@echo "  generate  - Build and run network generation"
	@echo "  test      - Test binary network loading"
	@echo "  check     - Check generated network files"
	@echo "  clean     - Remove generated files"
	@echo "  help      - Show this help message"

.PHONY: all clean generate check help
