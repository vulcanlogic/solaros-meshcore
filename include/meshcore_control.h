#pragma once

#include "solar_os_native_library_abi.h"
#include "solar_os_native_messages_abi.h"

#define MESHCORE_LIBRARY_ID "messaging-meshcore"
#define MESHCORE_CONTROL_ABI 2U

enum { MESHCORE_RADIO = 1, MESHCORE_BLE = 2 };

typedef int (*meshcore_write_fn)(const char *text, size_t size, void *user);

typedef struct {
    uint32_t abi_version, struct_size;
    int (*command)(meshcore_write_fn write, void *user, int argc, char **argv);
    int (*start)(unsigned backend, int argc, const char *const *argv);
    void (*poll)(unsigned backend);
    void (*cancel)(unsigned backend);
    void (*stop)(unsigned backend);
    bool (*next)(unsigned backend, solar_os_messaging_provider_id_t *cursor,
                 solar_os_messaging_provider_status_t *status);
} meshcore_control_v2_t;

static inline int meshcore_open(
    const void *(*lookup)(const char *, uint32_t, uint32_t),
    const solar_os_native_library_service_api_v1_t **libraries,
    solar_os_native_handle_t *lease, const meshcore_control_v2_t **control)
{
    *libraries = lookup(SOLAR_OS_NATIVE_LIBRARY_SERVICE, SOLAR_OS_NATIVE_LIBRARY_ABI,
                         sizeof(**libraries));
    if (!*libraries) return SOLAR_OS_NATIVE_ERROR_NOT_SUPPORTED;
    const void *table = NULL;
    int result = (*libraries)->acquire(MESHCORE_LIBRARY_ID, MESHCORE_CONTROL_ABI,
                                      sizeof(**control), lease, &table);
    *control = table;
    return result;
}
