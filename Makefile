SYSROOT  = $(shell xcrun --show-sdk-path)
CXX      = clang++
CXXFLAGS += -std=c++17
LIBS += -lraylib
LDFLAGS  = -arch arm64 -isysroot $(SYSROOT) -L/opt/homebrew/lib -lraylib -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo


SRCS = main.cpp GameRules.cpp Cactus.cpp Mushroom.cpp Knife.cpp SaveSystem.cpp Animation.cpp AssetManager.cpp
OBJS = $(SRCS:.cpp=.o)
TARGET = main

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(OBJS) -o $(TARGET) $(LDFLAGS)

$(OBJS): $(wildcard *.hpp)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Everything the rules need. No raylib, so these build without it.
RULES_OBJS = GameRules.o Cactus.o Mushroom.o Knife.o

test: test-rules test-save

test-rules: test_runner
	./test_runner

simulate: test_runner
	./test_runner simulate

test_runner: HeadlessTest.cpp $(RULES_OBJS) $(wildcard *.hpp)
	$(CXX) $(CXXFLAGS) HeadlessTest.cpp $(RULES_OBJS) -o test_runner

test-save: SaveTest.cpp SaveSystem.o
	$(CXX) $(CXXFLAGS) SaveTest.cpp SaveSystem.o -o save_test $(LDFLAGS)
	./save_test

.PHONY: all test test-rules test-save simulate clean

clean:
	rm -f $(OBJS) $(TARGET) test_runner save_test
