# Git Quest build file.
#   make        build the game (./gitquest)
#   make run    build and start the game
#   make test   build and run the unit tests
#   make clean  delete everything that was built

CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -g -MMD -MP
BUILD    := build

# Every .cpp in src/ is part of the game. main.cpp is left out of the
# tests so the test program can have its own main().
GAME_SRC := $(wildcard src/*.cpp)
LIB_SRC  := $(filter-out src/main.cpp,$(GAME_SRC))
TEST_SRC := $(wildcard tests/*.cpp)

GAME_OBJ := $(GAME_SRC:%.cpp=$(BUILD)/%.o)
LIB_OBJ  := $(LIB_SRC:%.cpp=$(BUILD)/%.o)
TEST_OBJ := $(TEST_SRC:%.cpp=$(BUILD)/%.o)

.PHONY: all run test clean

all: gitquest

gitquest: $(GAME_OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $^

$(BUILD)/test_runner: $(LIB_OBJ) $(TEST_OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $^

# Compile one .cpp into build/<same path>.o
$(BUILD)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -Isrc -c $< -o $@

run: gitquest
	./gitquest

test: $(BUILD)/test_runner
	./$(BUILD)/test_runner

clean:
	rm -rf $(BUILD) gitquest

# Rebuild a .cpp when a header it includes changes.
-include $(GAME_OBJ:.o=.d) $(TEST_OBJ:.o=.d)
