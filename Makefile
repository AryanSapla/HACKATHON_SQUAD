BUILD_DIR := build

.PHONY: configure build run sample stress clean

configure:
	cmake -S . -B $(BUILD_DIR)

build: configure
	cmake --build $(BUILD_DIR) --config Release

run: build
	./$(BUILD_DIR)/hackathon_squad

sample: build
	./$(BUILD_DIR)/hackathon_squad < tests/sample1.in

stress: build
	python3 tests/stress_test.py

clean:
	rm -rf $(BUILD_DIR)
