# DL_DEMO_FMU_Impl

FMI 2.0 Co-Simulation FB for the four-channel virtualExtruderPinnFMU.
Only FB_VIRTUAL_EXTRUDER_FMU is exported. No CK library or DEMO_MODERN_API switch.

## Build / deployment

Use the Corner AArch64 Linux toolchain. Configure, build, install in a clean build directory.
Replace include/inc_fmu/virtualExtruderPinnFMU.fmu with the actual ZIP FMU before installation.
The repository file is a placeholder. Install copies the FMU into the package fmu/ folder;
it does not deploy or extract it on the controller.

On the Linux target, deploy and extract the actual FMU into /opt/virtualExtruderPinnFMU
(or configure FMU_DEFAULT_ROOT at build time, or set VIRTUAL_EXTRUDER_FMU_ROOT in the
application process environment to an absolute path). Ensure the target user can read
modelDescription.xml, binaries/linux64/<modelIdentifier>.so and resources/.
The shared object must be AArch64 and its runtime dependencies must be installed.
The Windows/non-Linux build is compile-only: Stage 1 returns Error 105.

## FB contract

IEC arrays are 0..3, FMI names are 1..4. MV is percent 0..100, temperature is in degrees C.
SampleTime is seconds, latched in Stage 1 (default 0.1). Schedule Stage 3 exactly once
per configured sample interval. No internal wall-clock scheduler. AmbientTemperature
and InitialTemperature are latched in Stage 1. The 44 identified thermal parameters
are exposed as 11 IEC inputs (44 REAL elements), selected at Stage 1 by UseDefaultParameters (default TRUE).
TRUE selects the private CPP constants from arm_fmu_test.cpp; FALSE selects the 44 IEC input values.
The selected snapshot is validated before loading the FMU. IEC input members are never overwritten.
InitialTemperature is supplied by the caller in both modes; explicitly set all four values to 25 for the reference test.
GMat is row-major: index i*4+j maps to G_mat[i+1,j+1]. All are applied only at Stage 1.
Capacity must be positive; other physical coefficients must be nonnegative and finite.
All model parameter CSV Initial Value fields are blank; no array initializer syntax is used.
The FMU XML defaults differ from these identified values.

Stage 0 idle/free; 1 load/instantiate/configure; 2 setup/init/read initial PV;
3 set four MV, do one FMI step, read six temperatures; 4 terminate/free then 0.
Ready indicates valid initialized instance. PV is held on stop/error, not reset to zero;
ignore outputs when Ready is false. Error latches until Stage 1 or __Init.
Error 100 invalid input, 101 load/symbol failure, 102 metadata, 103 instantiate,
104 invalid stage, 105 unsupported platform, 106 unexpected exception,
107 invalid output, 108 FMI version/platform mismatch, 201..205 FMI non-OK status (including Warning).
Each FB owns its own component and callback lifetime. FMU multi-instance support
and actual Corner ABI, execution time and real model behavior require target verification.
Do not use as a physical safety controller.

## Acceptance test

UseDefaultParameters TRUE, Stage 1 -> 2 -> 3, initial temperature [25,25,25,25], ambient 25, SampleTime 0.1.
Set MV [100,0,0,0], call Stage 3 ten times; SimulationTime approximately 1.0,
PV[0] should increase, all outputs finite. Stage 4 -> 0; restart and compare.
Compare against the standalone arm_fmu_test.cpp using the same model and inputs.
Test two FB instances separately; verify missing FMU, invalid MV and stop/restart.

## Runtime diagnostics

Stage 1 logs missing XML, dlopen/dlsym errors and version mismatch to stderr.
Expected binary: binaries/linux64/virtualExtruderPinnFMU_fmi2.so.
The inspected ELF requires AArch64, GLIBC_2.32, GLIBCXX_3.4.30 and CXXABI_1.3.9.
Check target with ldd -v on the actual shared object. The repository SO is a placeholder.
The resource directory contents and actual target compatibility remain unverified.
