CC       = gcc
CXX      = g++
CFLAGS   = -std=c11 -Wall -Wextra -Wpedantic -Iinclude
CXXFLAGS = -std=c++17 -Wall -Wextra -Iinclude
LDFLAGS  = -lgtest_main -lgtest -pthread

BUILD_DIR = build
APP_BIN   = vaccine_compliance
TEST_BIN  = run_tests

HEADERS   = $(wildcard include/*.h)
CORE_SRCS = src/validation.c src/compliance.c src/batch.c src/file_handler.c src/report.c
APP_SRCS  = src/main.c $(CORE_SRCS)
TEST_SRCS = $(wildcard tests/*.cpp)

CORE_OBJS = $(patsubst src/%.c, $(BUILD_DIR)/%.o, $(CORE_SRCS))
APP_OBJS  = $(patsubst src/%.c, $(BUILD_DIR)/%.o, $(APP_SRCS))
TEST_OBJS = $(patsubst tests/%.cpp, $(BUILD_DIR)/%.o, $(TEST_SRCS))

.PHONY: all run test clean

all: $(APP_BIN)

$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/%.o: src/%.c $(HEADERS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: tests/%.cpp $(HEADERS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(APP_BIN): $(APP_OBJS)
	$(CC) $(CFLAGS) $^ -o $@

run: $(APP_BIN)
	./$(APP_BIN)

$(TEST_BIN): $(CORE_OBJS) $(TEST_OBJS)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)

test: $(TEST_BIN)
	./$(TEST_BIN)

clean:
	rm -rf $(BUILD_DIR) $(APP_BIN) $(TEST_BIN)
