# V04.2b shared FMU integration

The original binary belongs at ../virtualExtruderPinnFMU/binaries/linux64/virtualExtruderPinnFMU_fmi2.so (replace the repository placeholder locally). Alternatively set FMU_SHARED_LIBRARY to the actual file. Only ELF64 little-endian AArch64 ET_DYN is accepted.

Build and install the wrapper archive and FMU shared object. The installed package config resolves the shared object relative to itself and propagates the link dependency to Corner. No archive merge or explicit dlopen is used. Stage 1 checks fmi2GetVersion() == 2.0; Stage 3 remains loopback.

Check UPG.SO DT_NEEDED and FMI imports before downloading. Packaging the shared object in the development library does not establish that Corner deploys it to RTS. Verify runtime loader availability and ABI compatibility on the target. No runtime deployment path is assumed.
