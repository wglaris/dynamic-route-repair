CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -O2
PYTHON ?= python3
TARGET = build/grid-route

.PHONY: all demo test sanitize clean

all: $(TARGET)

$(TARGET): src/grid_route.c
	mkdir -p build
	$(CC) $(CFLAGS) $< -o $@

demo: $(TARGET)
	./$(TARGET) < examples/changing-obstacles.txt

test: $(TARGET)
	$(PYTHON) tests/test_routes.py ./$(TARGET)

sanitize:
	mkdir -p build
	$(CC) -std=c11 -Wall -Wextra -Wpedantic -g -O1 -fno-omit-frame-pointer -fsanitize=address,undefined src/grid_route.c -o build/grid-route-sanitize
	$(PYTHON) tests/test_routes.py ./build/grid-route-sanitize

clean:
	rm -rf build
