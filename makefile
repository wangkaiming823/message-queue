CMAKE ?= cmake
BUILD_DIR ?= build
JOBS ?= 4
.PHONY: all test configure clean
all: configure
	$(CMAKE) --build $(BUILD_DIR) -j$(JOBS)
configure:
	$(CMAKE) -S . -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=Debug
test: all
	ctest --test-dir $(BUILD_DIR) --output-on-failure
clean:
	$(CMAKE) --build $(BUILD_DIR) --target clean
