CXX := clang++
CXXFLAGS := -std=c++20 -Wall -Wextra -Wpedantic -Werror
OPT_FLAGS := -O2
SAN_FLAGS := -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer

BUILD_DIR := build
TARGET := $(BUILD_DIR)/rootlock
TEST_TARGET := $(BUILD_DIR)/test_runner

SRCS := $(wildcard src/*.cpp)
TEST_SRCS := $(filter-out src/main.cpp, $(SRCS)) $(wildcard tests/*.cpp)
ALL_FILES := $(wildcard src/*.hpp src/*.cpp tests/*.cpp)

.PHONY: all build san test fmt clean

all: build

build:
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(OPT_FLAGS) $(SRCS) -o $(TARGET)

san:
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(SRCS) -o $(TARGET)

test:
	@mkdir -p $(BUILD_DIR)
	@if [ -n "$(wildcard tests/*.cpp)" ]; then \
		$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(TEST_SRCS) -o $(TEST_TARGET) && ./$(TEST_TARGET); \
	else \
		echo "No test files found in tests/"; \
	fi

fmt:
	@if [ -n "$(ALL_FILES)" ]; then \
		clang-format -i $(ALL_FILES); \
	fi

clean:
	rm -rf $(BUILD_DIR)