BUILD_DIR := build

.PHONY: all test clean

all: test

$(BUILD_DIR)/test_rhythm:
	cmake -B $(BUILD_DIR) -S . -DCMAKE_BUILD_TYPE=Debug --log-level=WARNING
	cmake --build $(BUILD_DIR)

test: $(BUILD_DIR)/test_rhythm
	./$(BUILD_DIR)/test_rhythm

clean:
	rm -rf $(BUILD_DIR)
