#include "meshcore_control.h"
#include "solar_os_native_client.h"

static int write_console(const char *text, size_t size, void *user)
{
    const solar_os_native_host_api_v1_t *host = user;
    return host->write_utf8(text, size);
}

int app_main(int argc, char **argv)
{
    const solar_os_native_host_api_v1_t *host = solar_os_native_host_get(
        SOLAR_OS_NATIVE_THROUGH(solar_os_native_host_api_v1_t, get_service));
    if (!host || !host->get_service || !host->write_utf8)
        return SOLAR_OS_NATIVE_ERROR_NOT_SUPPORTED;
    const solar_os_native_library_service_api_v1_t *libraries;
    const meshcore_control_v2_t *control;
    solar_os_native_handle_t lease;
    int result = meshcore_open(host->get_service, &libraries, &lease, &control);
    if (result != SOLAR_OS_NATIVE_OK) {
        static const char message[] = "MeshCore provider unavailable. Install the MeshCore package for this firmware.\n";
        host->write_utf8(message, sizeof(message) - 1);
        return result;
    }
    result = control->command(write_console, (void *)host, argc, argv);
    (void)libraries->release(lease);
    return result;
}
