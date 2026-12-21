#define MESHCORE_JOB_ID "meshcore-ble-worker"
#define MESHCORE_JOB_NAME "meshcore-ble"
#define MESHCORE_JOB_SUMMARY "Maintain configured MeshCore BLE companion instances"
#define MESHCORE_BACKEND MESHCORE_BLE
#define MESHCORE_STACK_BYTES 8192U
#define MESHCORE_POLL_MS 20U

#include "../worker.c"
