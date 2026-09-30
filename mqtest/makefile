CMAKE ?= cmake
BUILD_DIR ?= ../build
.PHONY: all test clean
all:
	$(CMAKE) -S .. -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=Debug
	$(CMAKE) --build $(BUILD_DIR) -j4
test: all
	ctest --test-dir $(BUILD_DIR) --output-on-failure
mq_%test: all
	$(CMAKE) --build $(BUILD_DIR) --target $@
clean:
	$(CMAKE) --build $(BUILD_DIR) --target clean
