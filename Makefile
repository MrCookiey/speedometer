# Speedometer Makefile for Raspberry Pi 5 / macOS test harness
# Build on Pi: make
# Build test on Mac: make test
# Clean: make clean

CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Iinclude
LDFLAGS = -lm -lpthread

SRCDIR = src
INCDIR = include
BUILD = build

# Main firmware sources (for Pi 5)
SOURCES = $(SRCDIR)/main.cpp \
	$(SRCDIR)/signals/signal_reader.cpp \
	$(SRCDIR)/signals/signal_converter.cpp \
	$(SRCDIR)/display/lcd_renderer.cpp \
	$(SRCDIR)/display/lcd_drawing.cpp \
	$(SRCDIR)/sensors/sensors_impl.cpp \
	$(SRCDIR)/spi_wrapper.cpp

# Test harness sources (for macOS development)
TEST_SOURCES = $(SRCDIR)/main_sim.cpp \
	$(SRCDIR)/signals/signal_converter.cpp

TEST_TARGET = speedometer-test

# Object files with build dir prefix
TEST_OBJS = $(patsubst $(SRCDIR)/%.cpp, $(BUILD)/%.o, $(TEST_SOURCES))

.PHONY: all clean run test test-run test-manual

all: $(BUILD) $(TARGET)

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/%.o: $(SRCDIR)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(TARGET): $(patsubst $(SRCDIR)/%.cpp, $(BUILD)/%.o, $(SOURCES))
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)

$(TEST_TARGET): $(TEST_OBJS)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)

clean:
	rm -rf $(BUILD) $(TARGET) $(TEST_TARGET)

run: $(TARGET)
	sudo ./$(TARGET)

test: $(TEST_TARGET)
	./$(TEST_TARGET) --unit-tests

test-run: $(TEST_TARGET)
	./$(TEST_TARGET) --test accelerate

test-manual: $(TEST_TARGET)
	./$(TEST_TARGET) --manual
