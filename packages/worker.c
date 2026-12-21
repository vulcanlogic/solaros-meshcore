#include <errno.h>
#include <inttypes.h>
#include <stdatomic.h>
#include <string.h>

#include "meshcore_control.h"
#include "solar_os_native_client.h"
#include "solar_os_native_job_abi.h"

static const solar_os_native_thread_api_v1_t *threads;
static const solar_os_native_time_api_v1_t *time_api;
static const solar_os_native_libc_api_v1_t *libc;
static solar_os_native_lookup_fn lookup;
static const solar_os_native_library_service_api_v1_t *libraries;
static const meshcore_control_v2_t *control;
static solar_os_native_handle_t library_lease;
static atomic_bool stop_requested;
static void *worker;

static void run(void *unused)
{
    (void)unused;
    while (!atomic_load(&stop_requested)) {
        control->poll(MESHCORE_BACKEND);
        time_api->sleep_ms(MESHCORE_POLL_MS);
    }
    control->stop(MESHCORE_BACKEND);
}

static void release_library(void)
{
    (void)libraries->release(library_lease);
    library_lease = 0;
    control = NULL;
}

static void stop(void)
{
    if (!worker) return;
    atomic_store(&stop_requested, true);
    control->cancel(MESHCORE_BACKEND);
    if (threads->worker_join(worker) != 0) return;
    worker = NULL;
    release_library();
}

static int start(int argc, char **argv)
{
    if (worker || library_lease) return SOLAR_OS_NATIVE_ERROR_INVALID_STATE;
    if (argc && strlen(argv[0]) == sizeof(MESHCORE_JOB_NAME) - 1 &&
        memcmp(argv[0], MESHCORE_JOB_NAME, sizeof(MESHCORE_JOB_NAME)) == 0) {
        ++argv;
        --argc;
    }

    int result = meshcore_open(lookup, &libraries, &library_lease, &control);
    if (result != SOLAR_OS_NATIVE_OK) return result;
    result = control->start(MESHCORE_BACKEND, argc, (const char *const *)argv);
    if (result != SOLAR_OS_NATIVE_OK) {
        release_library();
        return result;
    }

    atomic_store(&stop_requested, false);
    int error = threads->worker_start(&worker, run, NULL, MESHCORE_STACK_BYTES, 0);
    if (error) {
        control->stop(MESHCORE_BACKEND);
        release_library();
        return error == ENOMEM ? SOLAR_OS_NATIVE_ERROR_NO_MEMORY : SOLAR_OS_NATIVE_ERROR_FAILED;
    }
    return SOLAR_OS_NATIVE_OK;
}

static void print(solar_os_native_job_write_fn write, void *user, const char *format, ...)
{
    char line[180];
    va_list args;
    va_start(args, format);
    int length = libc->format(line, sizeof(line), format, args);
    va_end(args);
    if (length > 0) {
        size_t bytes = (size_t)length < sizeof(line) ? (size_t)length : sizeof(line) - 1;
        write(line, bytes, user);
    }
}

static void detail(solar_os_native_job_write_fn write, void *user)
{
    const solar_os_native_library_service_api_v1_t *detail_libraries;
    const meshcore_control_v2_t *api;
    solar_os_native_handle_t lease;
    if (meshcore_open(lookup, &detail_libraries, &lease, &api) != SOLAR_OS_NATIVE_OK) return;
    solar_os_messaging_provider_id_t cursor = 0;
    solar_os_messaging_provider_status_t status;
    while (api->next(MESHCORE_BACKEND, &cursor, &status)) {
        print(write, user, "  %s (%" PRIu32 "): %s %s\n", status.name, cursor,
            status.connected ? "connected" : status.running ? "running" : "stopped", status.detail);
    }
    (void)detail_libraries->release(lease);
}

int app_main(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    const solar_os_native_job_host_api_v1_t *host = solar_os_native_job_host_v1();
    if (!host || !host->get_service || !host->register_job) return SOLAR_OS_NATIVE_ERROR_NOT_SUPPORTED;
    lookup = host->get_service;
    threads = solar_os_native_thread_get(lookup, SOLAR_OS_NATIVE_THROUGH(solar_os_native_thread_api_v1_t, worker_join));
    time_api = solar_os_native_time_get(lookup, sizeof(*time_api));
    libc = solar_os_native_libc_get(lookup, SOLAR_OS_NATIVE_THROUGH(solar_os_native_libc_api_v1_t, format));
    if (!threads || !time_api || !libc) return SOLAR_OS_NATIVE_ERROR_NOT_SUPPORTED;

    static const solar_os_native_detailed_job_descriptor_v1_t descriptor = {
        .named = {
            .base = {
                .abi_version = SOLAR_OS_NATIVE_JOB_LIFECYCLE_ABI, .struct_size = sizeof(descriptor),
                .id = MESHCORE_JOB_ID, .summary = MESHCORE_JOB_SUMMARY,
                .start = start, .stop = stop,
            },
            .name = MESHCORE_JOB_NAME,
        },
        .detail = detail,
    };
    return host->register_job(&descriptor.named.base);
}
