# ARM FMI 2 example

This folder is a standalone example for `virtualExtruderPinnFMU.fmu` on
AArch64 Linux. It contains the FMU, `arm_fmu_test.cpp`, two FMI 2 headers,
`CMakeLists.txt`, and a prebuilt `arm_pinn_fmu_test` executable.

The source sets all 44 identified thermal parameters through FMI before
initialization. It applies MV `[100, 0, 0, 0]` percent for ten 0.1-second
steps and prints every PV and MV. Edit the constants in `arm_fmu_test.cpp`
to try another parameter set or input pattern; rebuild the example executable
after editing it. The FMU itself does not need rebuilding for parameter changes.

## Run the prebuilt executable

```sh
unzip virtualExtruderPinnFMU.fmu -d virtualExtruderPinnFMU
chmod +x arm_pinn_fmu_test
./arm_pinn_fmu_test ./virtualExtruderPinnFMU
```

## Build on the ARM device

Install an AArch64 C++17 compiler, CMake, and a build tool such as Make or
Ninja. The FMI headers are already in `include/fmi`.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
unzip virtualExtruderPinnFMU.fmu -d virtualExtruderPinnFMU
./build/arm_pinn_fmu_test ./virtualExtruderPinnFMU
```

The example calls `dlopen`/`dlsym` from the Linux C library to load the
extracted `binaries/linux64/*.so`. No separate FMI or fmu4cpp runtime is
needed. The executable and FMU need compatible AArch64 glibc, libstdc++,
libm, and libgcc_s. `unzip` is needed only to extract the `.fmu` archive.
The included FMI 2 headers are from the Modelica Association FMI Standard
and retain their 2-Clause BSD license notices.
