# Makefile (alternative to CMake)

CXX := g++
CXXFLAGS := -std=c++17 -Wall -O2 -pthread
LDFLAGS := -lsqlite3 -lssl -lcrypto -pthread

SRC_DIR := src
BUILD_DIR := build
INCLUDE_DIR := include

SOURCES := $(wildcard $(SRC_DIR)/*.cpp)
OBJECTS := $(patsubst $(SRC_DIR)/%.cpp,$(BUILD_DIR)/%.o,$(SOURCES))
TARGET := $(BUILD_DIR)/cloud_server

# Default target
all: $(TARGET)

$(TARGET): $(OBJECTS) | $(BUILD_DIR)
	@echo "Linking..."
	$(CXX) $(OBJECTS) $(LDFLAGS) -o $@
	@echo "Build complete! Binary: $(TARGET)"

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp | $(BUILD_DIR)
	@echo "Compiling $<..."
	$(CXX) $(CXXFLAGS) -I$(INCLUDE_DIR) -c $< -o $@

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

# Clean build artifacts
clean:
	rm -rf $(BUILD_DIR)
	@echo "Clean complete!"

# Run the server
run: $(TARGET)
	./$(TARGET)

# Install dependencies (Ubuntu/Debian)
deps:
	sudo apt-get update
	sudo apt-get install -y libsqlite3-dev libssl-dev

# Watch and rebuild
watch:
	while true; do \
		inotifywait -e modify $(SRC_DIR)/*.cpp && make clean && make; \
	done

.PHONY: all clean run deps watch