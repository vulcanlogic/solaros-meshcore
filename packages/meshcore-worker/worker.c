#define MESHCORE_JOB_ID "meshcore-worker"
#define MESHCORE_JOB_NAME "meshcore"
#define MESHCORE_JOB_SUMMARY "Maintain configured MeshCore radio instances"
#define MESHCORE_BACKEND MESHCORE_RADIO
#define MESHCORE_STACK_BYTES 7168U
#define MESHCORE_POLL_MS 5U

#include "../worker.c"
