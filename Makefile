CXX ?= c++
CXXFLAGS ?= -O2
FLAGS := -std=c++11 -Wall -Wextra -pedantic -Isrc
CORE := build/equipment.o build/loan.o build/loan_desk.o build/storage.o
TESTS := build/t1_equipment build/t3_loan_desk build/t4_storage

.PHONY: all run demo test clean
all: build/desk

build:
	mkdir -p build

build/%.o: src/%.cpp Makefile | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(FLAGS) -MMD -MP -c $< -o $@

build/desk: app/main.cpp $(CORE)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(FLAGS) $^ $(LDFLAGS) $(LDLIBS) -o $@

build/t%: tests/t%.cpp $(CORE)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(FLAGS) -UNDEBUG $^ $(LDFLAGS) $(LDLIBS) -o $@

run: build/desk
	@mkdir -p data
	@./build/desk

# The sample session gets its own autosave, separate from make run.
demo: build/desk
	@set -eu; dir=$$(mktemp -d build/demo.XXXXXX); \
	trap 'rm -rf "$$dir"' EXIT; \
	mkdir "$$dir/data"; cp data/sample.txt "$$dir/data/loans.txt"; \
	(cd "$$dir" && ../desk)

test: build/desk $(TESTS)
	@sh tests/check.sh

clean:
	rm -f $(CORE) $(CORE:.o=.d) build/desk $(TESTS)

-include $(CORE:.o=.d)
