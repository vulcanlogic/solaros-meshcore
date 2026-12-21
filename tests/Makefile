FIRMWARE ?= ../../solar_os
BUILD_DIR ?= ../build/host-tests
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Werror
ENGINE := ../engine
HOST := $(FIRMWARE)/tests/host
SERVICES := $(FIRMWARE)/src/services
CRYPTO := ../vendor/meshcore/crypto
CPPFLAGS += -I$(ENGINE) -I$(SERVICES)
TESTS := meshcore_ble_protocol_test meshcore_channel_key_test meshcore_instances_test meshcore_stream_codec_test

.PHONY: test
test: $(addprefix $(BUILD_DIR)/,$(TESTS))
	@set -e; for test in $^; do "$$test"; done

$(BUILD_DIR):
	mkdir -p "$@"

$(BUILD_DIR)/meshcore_ble_protocol_test: meshcore_ble_protocol_test.c $(ENGINE)/solar_os_meshcore_ble_protocol.c | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -I$(HOST) $^ -o $@

$(BUILD_DIR)/meshcore_channel_key_test: meshcore_channel_key_test.cpp $(ENGINE)/solar_os_meshcore_channel_key.cpp \
		$(CRYPTO)/SHA256.cpp $(CRYPTO)/Hash.cpp $(CRYPTO)/Crypto.cpp | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -Wall -Wextra -Werror -I$(CRYPTO) $^ -o $@

$(BUILD_DIR)/meshcore_stream_codec_test: meshcore_stream_codec_test.c $(ENGINE)/solar_os_meshcore_stream_codec.c | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -I$(HOST) $^ -o $@

$(BUILD_DIR)/meshcore_instances_test: meshcore_instances_test.c $(ENGINE)/solar_os_meshcore_instances.c \
		$(HOST)/messaging_service_test.c $(SERVICES)/solar_os_native_meshcore.c \
		$(SERVICES)/solar_os_messaging_types.c $(SERVICES)/solar_os_messaging_discovery.c \
		$(SERVICES)/solar_os_storage.c | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -pthread -D_GNU_SOURCE -DpdTICKS_TO_MS\(ticks\)=\(ticks\) \
		-DSOLAR_OS_PACKAGE_SERVICE_MESHCORE=1 -DSOLAR_OS_PACKAGE_SERVICE_MESHCORE_BLE=1 \
		-include $(HOST)/compat.h -ffunction-sections -fdata-sections \
		-I$(HOST)/messaging_stubs -I$(HOST) -I$(FIRMWARE)/src -idirafter $(FIRMWARE)/include \
		-I$(FIRMWARE)/src/board -I$(FIRMWARE)/src/drivers \
		$(filter-out $(ENGINE)/solar_os_meshcore_instances.c $(HOST)/messaging_service_test.c,$^) \
		-Wl,--gc-sections \
		-Wl,--wrap=solar_os_storage_is_mounted,--wrap=solar_os_storage_sd_is_mounted \
		-Wl,--wrap=solar_os_storage_flash_is_mounted,--wrap=solar_os_storage_flash_mount_point \
		-Wl,--wrap=solar_os_storage_sd_mount_point \
		-Wl,--wrap=solar_os_storage_default_path,--wrap=solar_os_storage_mkdir \
		-Wl,--wrap=solar_os_storage_remove,--wrap=solar_os_storage_get_usage,--wrap=rename -o $@
