CMAKE ?= cmake
BUILD_DIR ?= ../build-linux
.PHONY: all publish_client consume_client queue_stats_client configure clean
all: publish_client consume_client queue_stats_client
configure:
	$(CMAKE) -S .. -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=Debug -DBITMQ_BUILD_NETWORK=ON
publish_client consume_client queue_stats_client: configure
	$(CMAKE) --build $(BUILD_DIR) --target $@ -j4
clean:
	$(CMAKE) --build $(BUILD_DIR) --target clean
