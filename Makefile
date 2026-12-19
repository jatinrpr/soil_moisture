CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror

FW_DIR := smart_plant_monitor
BUILD_DIR := build
SRCS := \
	$(FW_DIR)/sensor_processing.cpp \
	$(FW_DIR)/irrigation_logic.cpp \
	$(FW_DIR)/display_formatter.cpp

TEST_BIN := $(BUILD_DIR)/test_plant_logic

.PHONY: all build test clean

all: build

build: $(TEST_BIN)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(TEST_BIN): $(SRCS) tests/test_plant_logic.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -I$(FW_DIR) $(SRCS) tests/test_plant_logic.cpp -o $@

test: $(TEST_BIN)
	./$(TEST_BIN)

clean:
	rm -rf $(BUILD_DIR)
