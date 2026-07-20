CXX = clang
CXXFLAGS = -std=c++17 -Wall -Wextra -Ilib -Isrc -pthread

BUILD_DIR = build
TEST_DIR = tests

APP_TARGET = $(BUILD_DIR)/app
LIB_TARGET = $(BUILD_DIR)/libLogger.so

TEST_LIB_TARGET = $(BUILD_DIR)/test_lib_bin
TEST_PROC_TARGET = $(BUILD_DIR)/test_proc_bin

LIB_SRC = lib/Logger.cpp
APP_SRCS = src/main.cpp src/LogProcessor.cpp

TEST_LIB_SRC = $(TEST_DIR)/test_lib.cpp
TEST_PROC_SRC = $(TEST_DIR)/test_log_processing.cpp

LIB_OBJ = $(BUILD_DIR)/Logger.o
APP_OBJS = $(APP_SRCS:src/%.cpp=$(BUILD_DIR)/%.o)

LDFLAGS = -L$(BUILD_DIR) -lLogger -Wl,-rpath,'$$ORIGIN'

all: $(LIB_TARGET) $(APP_TARGET)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(LIB_TARGET): $(LIB_OBJ)
	$(CXX) -shared -o $@ $^

$(BUILD_DIR)/Logger.o: $(LIB_SRC) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -fPIC -c $< -o $@

$(APP_TARGET): $(APP_OBJS) | $(LIB_TARGET)
	$(CXX) $(APP_OBJS) -o $@ $(LDFLAGS)

$(BUILD_DIR)/%.o: src/%.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(TEST_LIB_TARGET): $(TEST_LIB_SRC) | $(LIB_TARGET) $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $< -o $@ $(LDFLAGS)

$(TEST_PROC_TARGET): $(TEST_PROC_SRC) $(BUILD_DIR)/LogProcessor.o | $(LIB_TARGET) $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)

test_lib: $(TEST_LIB_TARGET)
	@echo "\n--- Running Library Tests ---"
	@cd $(BUILD_DIR) && ./test_lib_bin

test_proc: $(TEST_PROC_TARGET)
	@echo "\n--- Running LogProcessor Tests ---"
	@cd $(BUILD_DIR) && ./test_proc_bin

test: test_lib test_proc

clean:
	rm -rf $(BUILD_DIR)

.PHONY: all clean test test_lib test_proc