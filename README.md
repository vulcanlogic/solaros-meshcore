# MeshCore for SolarOS

This ESP32-S3 bundle provides MeshCore messaging over a local packet radio or
through a MeshCore BLE companion. Install it with `pkg install meshcore` from a
matching SolarOS 5.0.0 catalog. This installs the `meshcore` command, the
`meshcore` and `meshcore-ble` background jobs, and the `messaging-meshcore`
provider. The local radio worker also supports peer-bound virtual serial ports.

In **Messages → Add instance**, choose **MeshCore radio** or **MeshCore BLE**.
Use **Start worker** in **Connections** after saving the instance. Transport
availability depends on the board and firmware flavor. See the
[SolarOS MeshCore manual](https://github.com/nilseuropa/solar_os/blob/main/doc/manual/meshcore.md)
for radio profiles, companion pairing, and stream configuration.

If upgrading from the standalone MeshCore library, run `pkg remove meshcore`
before installing the bundle. Saved instances and identities stay on the device.

## Build

Place this checkout beside SolarOS and use the matching target's ESP-IDF and
Xtensa toolchain. Configure each directory under `packages/` using CMake with
the toolchain on `PATH`. Build the `elf` target for `meshcore` and
`typed_elf` for the two workers and provider library. Pass
`SOLAROS_FIRMWARE_PROJECT_DIR` if the SolarOS checkout is elsewhere.
The provider uses SolarOS's versioned MeshCore host adapter and checks its SDK
layout. Set `SOLAROS_MESHCORE_ENVIRONMENT` or `SOLAROS_MESHCORE_SDK_BUILD_DIR`
to select a matching SDK.

Run the host tests with `make -C tests test` and
`python3 -m unittest discover -s tests`. The stack test uses the configured
ThinkNode M9 SDK, or a compile database named by `SOLAROS_MESHCORE_SDK`.

To include the signed bundle in a CID catalog, pass
`--module-root ../solaros-meshcore/packages --module meshcore` to CID's
`deploy_modules.sh`.

## Source dependencies

The [vendoring notes](vendor/meshcore/README.solaros.md) record the upstream
revision and SolarOS patches. SolarOS code retains its
[Apache 2.0 notice](LICENSE.md). Vendored sources carry their notices under
`vendor/`.
