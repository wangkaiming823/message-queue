CMAKE ?= cmake
BUILD_DIR ?= ../build-linux
.PHONY: mqserver clean
mqserver:
	$(CMAKE) -S .. -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=Debug -DBITMQ_BUILD_NETWORK=ON
	$(CMAKE) --build $(BUILD_DIR) --target mq_server -j4
clean:
	$(CMAKE) --build $(BUILD_DIR) --target clean
