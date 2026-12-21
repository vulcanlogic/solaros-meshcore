#include "library.h"
#include "meshcore_control.h"
#include "solar_os_native_message_provider_abi.h"
#include "solar_os_native_support.h"
#include "engine/meshcore_instances.h"
#include "engine/meshcore_stream.h"

int solar_os_meshcore_port_bind(const solar_os_meshcore_port_v1_t *port);

int meshcore_command(meshcore_write_fn write, void *user, int argc, char **argv);

static bool backend_available(unsigned kind)
{
    return (kind == MESHCORE_RADIO && solar_os_meshcore_platform->radio) ||
           (kind == MESHCORE_BLE && solar_os_meshcore_platform->ble);
}

static int worker_start(unsigned kind, int argc, const char *const *argv)
{
    if (!backend_available(kind)) return SOLAR_OS_NATIVE_ERROR_NOT_SUPPORTED;
    /* Native jobs preserve positive ESP-IDF start errors. */
    return argc ? solar_os_meshcore_instances_bind(kind, argc, argv) :
                  solar_os_meshcore_instances_init();
}

static int discover(solar_os_native_handle_t lease)
{
    (void)lease;
    return solar_os_native_result_value(solar_os_meshcore_instances_init());
}

static int shutdown(void)
{
    /* Messaging and Link use managed allocations while holding their own
     * locks. Reclaiming the provider from such a call could reenter them. */
    if (solar_os_meshcore_platform->reclaiming()) return SOLAR_OS_NATIVE_ERROR_BUSY;
    if (backend_available(MESHCORE_RADIO) && solar_os_meshcore_stream_count() != 0) {
        return SOLAR_OS_NATIVE_ERROR_BUSY;
    }
    if (solar_os_meshcore_instances_shutdown() != ESP_OK) {
        return SOLAR_OS_NATIVE_ERROR_BUSY;
    }
    solar_os_meshcore_stream_shutdown();
    return SOLAR_OS_NATIVE_OK;
}

static const solar_os_meshcore_library_v1_t api = {
    .abi_version = SOLAR_OS_MESHCORE_LIBRARY_ABI,
    .struct_size = sizeof(api),
    .begin = solar_os_meshcore_instance_begin,
    .end = solar_os_meshcore_legacy_end,
#define MESHCORE_CALL(group, result, name, params, args, fallback) .call_##name = name,
#include "api_calls.inc"
#undef MESHCORE_CALL
};

static const meshcore_control_v2_t control = {
    .abi_version = MESHCORE_CONTROL_ABI, .struct_size = sizeof(control),
    .command = meshcore_command, .start = worker_start,
    .poll = solar_os_meshcore_instances_poll, .cancel = solar_os_meshcore_instances_cancel,
    .stop = solar_os_meshcore_instances_stop, .next = solar_os_meshcore_instances_next,
};

static const solar_os_native_message_provider_discovery_v1_t discovery = {
    .abi_version = SOLAR_OS_NATIVE_MESSAGE_PROVIDER_DISCOVERY_ABI,
    .struct_size = sizeof(discovery), .discover = discover,
};

static int select_api(uint32_t abi, uint32_t minimum, const void **table)
{
    if (abi == control.abi_version && minimum <= sizeof(control)) {
        *table = &control;
    } else if (abi == discovery.abi_version && minimum <= sizeof(discovery)) {
        *table = &discovery;
    } else {
        return SOLAR_OS_NATIVE_ERROR_NOT_SUPPORTED;
    }
    return SOLAR_OS_NATIVE_OK;
}

int app_main(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    const solar_os_native_library_host_api_v1_t *host = solar_os_native_library_host_v1();
    if (!host || !host->get_service || !host->register_library)
        return SOLAR_OS_NATIVE_ERROR_NOT_SUPPORTED;
    const solar_os_native_meshcore_host_api_v1_t *adapter = host->get_service(
        SOLAR_OS_NATIVE_MESHCORE_HOST_SERVICE, SOLAR_OS_NATIVE_MESHCORE_HOST_ABI, sizeof(*adapter));
    if (!adapter || !adapter->get_port) return SOLAR_OS_NATIVE_ERROR_NOT_SUPPORTED;
    const solar_os_meshcore_port_v1_t *port = adapter->get_port();
    int result = solar_os_meshcore_port_bind(port);
    if (result != SOLAR_OS_NATIVE_OK) return result;

    if (port->radio) solar_os_meshcore_install_backend();
    if (port->ble) solar_os_meshcore_ble_install_backend();
    static const solar_os_native_library_versioned_descriptor_v1_t descriptor = {
        .base = {
            SOLAR_OS_NATIVE_LIBRARY_LIFECYCLE_ABI, sizeof(descriptor),
            SOLAR_OS_MESHCORE_LIBRARY_ID, "MeshCore messaging provider",
            (const solar_os_native_library_api_header_v1_t *)&api, shutdown,
        },
        .select_api = select_api,
    };
    return host->register_library(&descriptor.base);
}
