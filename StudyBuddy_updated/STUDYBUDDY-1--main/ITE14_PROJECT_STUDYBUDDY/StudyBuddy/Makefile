CC     = gcc
CFLAGS = -Wall -Wextra -Wpedantic -std=c99 -Iinclude
SRC    = $(wildcard src/*.c)
LIB    = $(filter-out src/main.c,$(SRC))
TESTS  = $(wildcard tests/test_*.c)

StudyBuddy: $(SRC) $(wildcard include/*.h)
	$(CC) $(CFLAGS) $(SRC) -o StudyBuddy

run: StudyBuddy
	./StudyBuddy

# Prints every experiment (sort/search/hash/allocation tables) for the report
bench: StudyBuddy
	./StudyBuddy --bench

test:
	@for t in $(TESTS); do $(CC) $(CFLAGS) $$t $(LIB) -o test_run && ./test_run || exit 1; done; rm -f test_run

# Same tests with AddressSanitizer + UBSan (catches overflows and leaks)
test-asan:
	@for t in $(TESTS); do $(CC) $(CFLAGS) -g -fsanitize=address,undefined $$t $(LIB) -o test_run && ./test_run || exit 1; done; rm -f test_run

clean:
	rm -f StudyBuddy StudyBuddy.exe test_run
