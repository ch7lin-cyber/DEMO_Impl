# IEC FB integration

Legacy build (default): cmake -S . -B build-legacy -DDEMO_MODERN_API=OFF
Modern build: cmake -S . -B build-modern -DDEMO_MODERN_API=ON
Supply the existing Corner SDK/toolchain settings as before. Use separate build directories.
Place real archives in include/cklib/lib; committed archives are intentional placeholders.
The profiles are mutually exclusive: legacy and modern CK_OUTPUT layouts differ and C symbols overlap. Simultaneous use in one executable requires symbol isolation and real archive inspection; not yet supported.

Stage 0 idle; 1 configure; 2 prepare; 3 one sample; 4 stop then 0. Caller must schedule stage 3 at the configured interval. Error and Done latch until stage 1 or __Init. MV outputs are percent (0..100); FRC limit inputs are raw tenths of percent (0..1000). Period is in 10 ms units; exciter SampleTime is seconds. SRS requires external bias stabilization and PV logging. Arrays support up to 16 channels; matrices packed row-major N*N. FRC-UT PV Q16.16 and SV tenths follow the example, despite the header PV comment discrepancy. Confirm with real library. No hardware safety arbitration is included. Factory registration assumes serialized execution. IEC array/type ABI and actual compilation/linking remain unverified.

FMU project/package naming is used in branch4; FMI/FMU runtime integration is not implemented yet. `DEMO_MODERN_API` remains the compile-time profile switch.
