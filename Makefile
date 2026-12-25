SAN ?= plain
WERROR ?=
BUILD := build/$(SAN)

CXXFLAGS := -std=c++20 -Wall -Wextra -Wpedantic -Wshadow -Isrc
ifeq ($(SAN),asan)
SANFLAGS := -fsanitize=address,undefined -fno-omit-frame-pointer -g
else ifeq ($(SAN),tsan)
SANFLAGS := -fsanitize=thread -fno-omit-frame-pointer -g
endif
ifeq ($(WERROR),1)
CXXFLAGS += -Werror
endif
CXXFLAGS += $(SANFLAGS)

HEADERS  := $(wildcard src/*/*.hpp)
TESTS    := $(wildcard tests/*_test.cpp)
TESTBINS := $(TESTS:tests/%.cpp=$(BUILD)/tests/%)
GTEST     = $(shell pkg-config --cflags --libs gtest_main)

$(BUILD)/inmemdb: src/server/main.cpp $(HEADERS)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $< -o $@

$(BUILD)/tests/%: tests/%.cpp $(HEADERS)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $< $(GTEST) -o $@

test: $(TESTBINS)
	@for t in $(TESTBINS); do $$t || exit 1; done

clean:
	rm -rf build

.PHONY: test clean
